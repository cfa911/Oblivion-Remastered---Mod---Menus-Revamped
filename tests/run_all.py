"""Run every test (Python and C++) and print one row per suite.

Usage (inside an MSVC x64 developer prompt):
    python tests/run_all.py <output-directory> [<Improved Wheels Plus checkout>]
Without the wheel checkout, integration_boundaries_tests.py is skipped.

A suite that cannot run here (for example it needs the game files) exits with SKIP_EXIT (77) and prints its reason as the
last line; it is reported as SKIP, not as a failure. Files that are not suites (drivers and harnesses that a parent test
compiles itself, helper scripts that need arguments) are listed in NOT_SUITES and reported as SKIP with the reason.
"""
import subprocess
import sys
from pathlib import Path

repo = Path(__file__).resolve().parents[1]
out = Path(sys.argv[1]).resolve()
wheel = sys.argv[2] if len(sys.argv) > 2 else None
out.mkdir(parents=True, exist_ok=True)
tests = repo / "tests"
rows = []
SKIP_EXIT = 77
NOT_SUITES = {
    "source_paths.py": None,   # helper module, not reported
    "run_all.py": None,
    "run_suites.py": "not a suite: runner for chosen suites (needs suite names)",
    "pack_pipeline_oracle.py": "not a suite: oracle helper of the ingame_pack parity tests (needs --paks/--retoc/--ddstools/--out)",
    "ingame_builder_parity_driver.cpp": "not a suite: driver compiled and run by ingame_builder_parity_tests.py",
    "ingame_pack_image_parity_driver.cpp": "not a suite: driver compiled and run by ingame_pack_image_parity_tests.py",
    "ingame_pack_parity_driver.cpp": "not a suite: driver compiled and run by ingame_pack_parity_tests.py and ingame_pack_layout_parity_tests.py",
    "ingame_pack_job_harness.cpp": "not a suite: developer harness (links src/builder/PackJob.cpp, needs a game plugins folder)",
    "ingame_live_preview_harness.cpp": "not a suite: developer harness (links src/builder/PackJob.cpp, needs a game plugins folder)",
}


def not_suite(path):
    """True when the file is no suite; reports it as skipped unless it is a silent helper."""
    if path.name not in NOT_SUITES:
        return False
    if NOT_SUITES[path.name]:
        rows.append((path.name, "skip", [NOT_SUITES[path.name]]))
    return True


for py in sorted(tests.glob("*.py")):
    if not_suite(py):
        continue
    work = out / py.stem
    work.mkdir(exist_ok=True)
    args = [sys.executable, str(py)]
    if py.name == "integration_boundaries_tests.py":   # reads the wheel's lookup bodies (read-only)
        if not wheel:
            rows.append((py.name, "skip", ["no wheel checkout given"]))
            continue
        args += [str(repo), wheel, str(work)]
    elif "sys.argv" in py.read_text(encoding="utf-8"):
        args.append(str(work))
    r = subprocess.run(args, cwd=repo, capture_output=True, text=True, errors="replace")
    (work / "log.txt").write_text(r.stdout + r.stderr, encoding="utf-8")
    rows.append((py.name, r.returncode, (r.stdout + r.stderr).strip().splitlines()[-1:] or [""]))

for cpp in sorted(tests.glob("*.cpp")):
    if not_suite(cpp):
        continue
    work = out / cpp.stem
    work.mkdir(exist_ok=True)
    exe = work / (cpp.stem + ".exe")
    c = subprocess.run(["cl", "/nologo", "/std:c++latest", "/EHsc", "/utf-8", f"/I{tests}", f"/I{repo / 'src'}",
                        str(cpp), f"/Fe{exe}", f"/Fo{work}\\"], cwd=work, capture_output=True, text=True, errors="replace")
    if c.returncode:
        (work / "log.txt").write_text(c.stdout + c.stderr, encoding="utf-8")
        rows.append((cpp.name, "compile-fail", c.stdout.strip().splitlines()[-3:]))
        continue
    r = subprocess.run([str(exe)], cwd=work, capture_output=True, text=True, errors="replace")
    (work / "log.txt").write_text(r.stdout + r.stderr, encoding="utf-8")
    rows.append((cpp.name, r.returncode, (r.stdout + r.stderr).strip().splitlines()[-1:] or [""]))

bad = skipped = 0
for name, code, tail in rows:
    if code == "skip" or code == SKIP_EXIT:
        skipped += 1
        print(f"SKIP | {name} | {' / '.join(tail)[:200]}")
        continue
    if code != 0:
        bad += 1
    print(f"{'PASS' if code == 0 else 'FAIL'} | {name} | exit {code} | {' / '.join(tail)[:140]}")
print(f"suites {len(rows)}, failing {bad}, skipped {skipped}")
sys.exit(1 if bad else 0)
