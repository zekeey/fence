"""Offline Mach-O package audit. Does not evaluate Gatekeeper or launch macOS."""
import hashlib, plistlib, struct, sys, zipfile, math

def check(filename, data):
    magic,count=struct.unpack_from(">II",data)
    assert magic==0xcafebabe and count==2, filename
    cpus=set()
    for i in range(count):
        cpu,sub,offset,length,align=struct.unpack_from(">IIIII",data,8+i*20)
        assert offset%(1<<align)==0
        arch={0x1000007:"x86_64",0x100000c:"arm64"}[cpu]
        cpus.add(arch)
        blob=memoryview(data)[offset:offset+length]
        header,cputype,subtype,ft,cmds,cmdsize=struct.unpack_from("<6I",blob)
        assert header==0xfeedfacf and cputype==cpu
        idx=32
        sig=0
        for j in range(cmds):
            kind,size=struct.unpack_from("<II",blob,idx)
            if kind==0x1d:
                sig,sz=struct.unpack_from("<II",blob,idx+8)
            if kind==2:
                sym,nsyms,strings,nbytes=struct.unpack_from("<4I",blob,idx+8)
            idx+=size
        assert sig>0
        marker,total,n=struct.unpack_from(">III",blob,sig)
        assert marker==0xfade0cc0
        hashes=0
        for j in range(n):
            item,delta=struct.unpack_from(">II",blob,sig+12+8*j)
            if item!=0:
                continue
            pos=sig+delta
            cd,cdlen,version,flags,hashoff,ident,special,pages,limit=struct.unpack_from(">9I",blob,pos)
            assert cd==0xfade0c02 and flags&2 and limit==sig
            hsize,htype,platform,log=struct.unpack_from(">4B",blob,pos+36)
            digest={1:hashlib.sha1,2:hashlib.sha256,3:hashlib.sha256,4:hashlib.sha384}[htype]
            width=1<<log
            assert math.ceil(limit/width)==pages
            for p in range(pages):
                h=pos+hashoff+p*hsize
                actual=digest(blob[p*width:min(limit,p*width+width)]).digest()[:hsize]
                assert actual==bytes(blob[h:h+hsize]),(arch,p)
                hashes+=1
        assert hashes
        if ft==6:
            symbols=bytes(blob[strings:strings+nbytes])
            assert b"_misura_init\x00" in symbols
        print(filename,arch,"ad hoc CodeDirectory. Verified",hashes,"page hashes.")
    assert len(cpus)==2

with zipfile.ZipFile(sys.argv[1]) as z:
    assert z.testzip() is None
    root="Misura.app/Contents/"
    info=plistlib.loads(z.read(root+"Info.plist"))
    assert info["CFBundleIdentifier"]=="studio.misura.duel"
    assert info["CFBundleName"]==info["CFBundleDisplayName"]==info["CFBundleExecutable"]=="Misura"
    assert info["LSApplicationCategoryType"]=="public.app-category.games"
    assert info["CFBundleShortVersionString"]==info["CFBundleVersion"]=="0.18.0"
    main="MacOS/"+info["CFBundleExecutable"]
    assert (z.getinfo(root+main).external_attr>>16)&0o111
    assert z.read(root+"Resources/Misura.pck")[:4]==b"GDPC"
    seals=plistlib.loads(z.read(root+"_CodeSignature/CodeResources"))
    for name,entry in seals["files2"].items():
        if "hash2" in entry:
            assert hashlib.sha256(z.read(root+name)).digest()==entry["hash2"]
    for path in [main,"Frameworks/libmisura.dylib"]:
        check(path,z.read(root+path))
    print("ZIP integrity, PCK header, executable bit and sealed file hashes verified.")
