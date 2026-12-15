#include "gdextension_interface.h"
#include "session.hpp"
namespace {
GDExtensionInterfaceGetProcAddress get;
GDExtensionClassLibraryPtr lib;
#define API(name,s) reinterpret_cast<GDExtensionInterface##name>(get(s))
struct Name{
 void* value=nullptr;
 explicit Name(const char*s){API(StringNameNewWithUtf8Chars,"string_name_new_with_utf8_chars")(&value,s);}
 ~Name(){API(VariantGetPtrDestructor,"variant_get_ptr_destructor")(GDEXTENSION_VARIANT_TYPE_STRING_NAME)(&value);}
};
struct Str{
 void* value=nullptr;
 ~Str(){API(VariantGetPtrDestructor,"variant_get_ptr_destructor")(GDEXTENSION_VARIANT_TYPE_STRING)(&value);}
 void init(const char*s){API(StringNewWithUtf8Chars,"string_new_with_utf8_chars")(&value,s);}
};
using Session=misura::Session;
void* make(void*,GDExtensionBool notify){
 Name base("RefCounted"),id("MisuraCore");
 auto obj=API(ClassdbConstructObject3,"classdb_construct_object3")(&base);
 API(ObjectSetInstance,"object_set_instance")(obj,&id,new Session);
 if(notify){
  Name parent("Object"),method("notification");
  auto m=API(ClassdbGetMethodBind,"classdb_get_method_bind")(&parent,&method,4023243586);
  int64_t code=0;GDExtensionBool reversed=false;
  const void*args[]={&code,&reversed};
  API(ObjectMethodBindPtrcall,"object_method_bind_ptrcall")(m,obj,args,nullptr);
 }
 return obj;
}
void drop(void*,void*p){delete static_cast<Session*>(p);}
void route(void*,void*instance,const void*const*args,GDExtensionInt n,void*ret,GDExtensionCallError*err){
 if(n!=1||!instance||API(VariantGetType,"variant_get_type")(args[0])!=GDEXTENSION_VARIANT_TYPE_STRING){
  err->error=GDEXTENSION_CALL_ERROR_INVALID_ARGUMENT;return;
 }
 Str input,output;
 API(GetVariantToTypeConstructor,"get_variant_to_type_constructor")(GDEXTENSION_VARIANT_TYPE_STRING)(&input,const_cast<void*>(args[0]));
 auto chars=API(StringToUtf8Chars,"string_to_utf8_chars");
 std::string msg(size_t(chars(&input,nullptr,0)),0);chars(&input,msg.data(),msg.size());
 std::string value=static_cast<Session*>(instance)->run(msg.c_str());output.init(value.c_str());
 API(VariantDestroy,"variant_destroy")(ret);
 API(GetVariantFromTypeConstructor,"get_variant_from_type_constructor")(GDEXTENSION_VARIANT_TYPE_STRING)(ret,&output);
 err->error=GDEXTENSION_CALL_OK;
}
void setup(void*,GDExtensionInitializationLevel l){
 if(l!=GDEXTENSION_INITIALIZATION_SCENE)return;
 Name id("MisuraCore"),base("RefCounted"),method("run"),empty("");
 GDExtensionClassCreationInfo6 ci{};ci.is_exposed=1;ci.create_instance_func=make;ci.free_instance_func=drop;
 API(ClassdbRegisterExtensionClass6,"classdb_register_extension_class6")(lib,&id,&base,&ci);
 Str hint;hint.init("");
 GDExtensionPropertyInfo info{GDEXTENSION_VARIANT_TYPE_STRING,&empty,&empty,0,&hint,6};
 GDExtensionClassMethodInfo mi{};mi.name=&method;mi.call_func=route;
 mi.method_flags=GDEXTENSION_METHOD_FLAG_VARARG|GDEXTENSION_METHOD_FLAG_NORMAL;
 mi.has_return_value=1;mi.return_value_info=&info;
 API(ClassdbRegisterExtensionClassMethod,"classdb_register_extension_class_method")(lib,&id,&mi);
}
void cleanup(void*,GDExtensionInitializationLevel l){
 if(l==GDEXTENSION_INITIALIZATION_SCENE){Name id("MisuraCore");API(ClassdbUnregisterExtensionClass,"classdb_unregister_extension_class")(lib,&id);}
}
}
extern "C" __attribute__((visibility("default"))) GDExtensionBool misura_init(GDExtensionInterfaceGetProcAddress g,GDExtensionClassLibraryPtr l,GDExtensionInitialization*init){
 get=g;lib=l;
 *init={GDEXTENSION_INITIALIZATION_SCENE,nullptr,setup,cleanup};return true;
}
