"""Build and run the tests on this computer. Only the separate trial uses --checkpoint.

python3 tests/run.py [name...], where "deck" stands for tests/deck_test.c
python3 tests/run.py --scanner [controls panel storage practice sections power]
"""
from concurrent.futures import ThreadPoolExecutor
from hashlib import sha256
import os
from pathlib import Path
import shlex
import subprocess
import sys
from time import monotonic

os.chdir(Path(__file__).resolve().parents[1])
trial = sys.argv[1:] == ["--checkpoint"]
scanner = sys.argv[1:2] == ["--scanner"]
OUT = Path("build/tests") / ("checkpoint" if trial else "scanner" if scanner else "")
LIBRARY = OUT / "hearkey.a"
COMPILER = os.environ.get("CC", "cc")
FLAGS = ("-std=c11", "-O2", "-g", "-Wall", "-Wextra", "-Wshadow",
         "-Wno-missing-field-initializers", "-Werror", "-fsanitize=address,undefined",
         "-fno-sanitize-recover=all", "-DFM1_HOST_TEST", "-Iapp", "-Iapp/synth", "-Isdk/include")
if trial:
    FLAGS += ("-DHEARKEY_CHECKPOINT_TRIAL",)
if scanner:
    FLAGS += ("-DTEST_SCANNER",)
# The board stands in for the cues. Their own test compiles them.
SOURCES = [Path("app/screen.c"),
           *sorted(path for path in Path("app/hearkey").glob("*.c") if path.stem != "cues"),
           *(Path("tests") / f"{name}.c" for name in ("board", "check", "learner"))]
TESTS = sorted(path.stem.removesuffix("_test") for path in Path("tests").glob("*_test.c"))


def requested():
    if trial:
        return ["trial"]
    supported = (["controls", "panel", "storage", "practice", "sections", "power"]
                 if scanner else TESTS + ["listening", "contrast", "opening_compare"])
    names = sys.argv[2 if scanner else 1:] or (supported if scanner else TESTS)
    if not set(names) <= set(supported):
        sys.exit("Choose tests from " + ", ".join(supported))
    # Every opening check includes the earlier shortcuts, even if the
    # caller remembered only the name of the original test.
    if "opening" in names:
        names = [*names, "opening_compare"]
    return list(dict.fromkeys(names))


def signature(command, paths):
    digest = sha256(compiler_version)
    digest.update(repr(command).encode())
    for path in paths:
        digest.update(str(path).encode() + b"\0")
        digest.update(sha256(path.read_bytes()).digest())
    return digest.hexdigest()


def build(output, command, inputs=(), dependencies=None):
    # Hash the actual project headers read by the compiler, including included C
    # files, and the output itself. Never reuse a test result.
    stamp = Path(f"{output}.sha256")

    def fingerprint():
        paths = [output, *inputs]
        if dependencies:
            rule = dependencies.read_text().replace("\\\n", " ")
            paths.extend(map(Path, shlex.split(rule.split(":", 1)[1])))
        return signature(command, paths)

    try:
        if stamp.read_text() == fingerprint():
            return
    except (FileNotFoundError, IndexError, ValueError):
        pass
    stamp.unlink(missing_ok=True)
    if output == LIBRARY:
        output.unlink(missing_ok=True)  # Drop members no longer in the project.
    subprocess.run(command, check=True)
    stamp.write_text(fingerprint())


def compile_source(source):
    output = OUT / f"{source.stem}.o"
    deps = Path(f"{output}.d")
    build(output, [COMPILER, *FLAGS, "-MMD", "-MF", deps, "-c", source, "-o", output],
          dependencies=deps)
    return output


def link(test):
    program = OUT / test
    source = "tests/checkpoint.c" if trial else f"tests/{test}_test.c"
    if test in ("listening", "contrast", "opening_compare"):
        source = f"tests/{test}.c"
    deps = Path(f"{program}.d")
    build(program, [COMPILER, *FLAGS, "-MMD", "-MF", deps, source, LIBRARY,
                    "-lm", "-o", program], [LIBRARY], deps)


def run(test):
    start = monotonic()
    command = [OUT / test]
    if test == "opening_compare":
        command = [sys.executable, "tests/opening_compare.py", *command]
    status = subprocess.run(command).returncode
    print(f"{test} took {monotonic() - start:.3f} s", file=sys.stderr, flush=True)
    return status


tests = requested()
start = monotonic()
compiler_version = subprocess.check_output([COMPILER, "--version"])
OUT.mkdir(parents=True, exist_ok=True)
if not trial:
    (OUT / "returns").mkdir(exist_ok=True)
with ThreadPoolExecutor() as pool:
    objects = list(pool.map(compile_source, SOURCES))
    build(LIBRARY, ["ar", "-rcs", LIBRARY, *objects], objects)
    list(pool.map(link, dict.fromkeys(tests)))
    ready = monotonic()
    print(f"Build took {ready - start:.3f} s", file=sys.stderr)
    # Collect every exit code, even after a failure.
    results = list(pool.map(run, tests))
    print(f"Tests took {monotonic() - ready:.3f} s", file=sys.stderr)
    sys.exit(any(results))
