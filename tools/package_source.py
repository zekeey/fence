"""Export a committed main branch, its history and the independent example."""
from pathlib import Path
from subprocess import check_call, check_output
from tempfile import TemporaryDirectory
from zipfile import ZIP_STORED, ZipFile
import sys


ROOT = Path(__file__).resolve().parents[1]


def git(*args):
    check_call(["git", *args], cwd=ROOT)


def archive(dest, prefix, *paths):
    git("archive", "--format=zip", "--prefix=" + prefix + "/",
        "--output=" + str(dest), "main", *paths)


def package(output):
    output.mkdir(parents=True, exist_ok=True)
    # Only local main and its tags belong in the handoff, never local configuration.
    with TemporaryDirectory(dir=output) as tmp:
        work = Path(tmp)
        bundle = work / "Misura.bundle"
        git("bundle", "create", str(bundle), "refs/heads/main", "--tags", "HEAD")
        git("bundle", "verify", str(bundle))
        source = work / "Misura-Source-and-Git.zip"
        archive(source, "Misura")
        with ZipFile(source, "a") as export:
            export.write(bundle, bundle.name, compress_type=ZIP_STORED)
            export.writestr("START-HERE.md",
                "# Misura 0.10.0\n\n"
                "See [the handoff](Misura/docs/HANDOFF.md) for the new wounds, "
                "balance, loss of strength and replay times. [Validation](Misura/docs/VALIDATION.md) "
                "lists results and remaining limits.\n\n"
                "Use the editable `Misura` directory or restore the complete local history.\n\n"
                "```sh\ngit clone Misura.bundle Misura-dev\ncd Misura-dev\n"
                "git remote remove origin\ngit describe --tags --exact-match\n```\n\n"
                "Follow [the build instructions](Misura/README.md#build-from-source) "
                "with Godot 4.8 stable, Python 3 and C++17.\n")

        kit = work / "Misura-Modules.zip"
        archive(kit, "Misura-Modules", "native", "examples", "game", "tests", "tools",
                "docs/MODULES.md", "docs/NOTICES.md", "docs/checks")
        demo = work / "example.zip"
        archive(demo, "Slide-only", "examples/slide", "native/motion/contact.hpp")
        with ZipFile(demo) as files, ZipFile(kit, "a") as export:
            for entry in files.infolist():
                if entry.is_dir():
                    continue
                content = files.read(entry)
                entry.filename = "Slide-only/" + Path(entry.filename).name
                export.writestr(entry, content)
            export.writestr("START-HERE.md",
                "# Misura modules\n\n"
                "Enter `Slide-only` and run `./run.sh` with a C++17 compiler. "
                "The example has no engine or game dependencies.\n\n"
                "See [the module guide](Misura-Modules/docs/MODULES.md) for each "
                "interface, consumer and test. To run the integrated checks, enter "
                "`Misura-Modules` with Godot 4.8 stable and Python 3 available.\n\n"
                "```sh\n./tools/native.sh\ngodot --headless --path game --import\n"
                "./tools/test.sh\n```\n")

        for artifact in (source, kit):
            with ZipFile(artifact) as files:
                if files.testzip() is not None:
                    raise ValueError(f"Invalid archive {artifact.name}")
            print(artifact.replace(output / artifact.name))


if __name__ == "__main__":
    if check_output(["git", "branch", "--show-current"], cwd=ROOT).strip() != b"main":
        sys.exit("Check out main before exporting a handoff.")
    package(Path(sys.argv[1]).resolve() if len(sys.argv) > 1 else ROOT / "outputs")
