"""Compiles the levelling maths and the GPS reader with g++ and runs its checks."""
import pathlib, shutil, subprocess
import pytest

HERE = pathlib.Path(__file__).parent


@pytest.mark.skipif(shutil.which("g++") is None, reason="needs g++")
def test_level_core(tmp_path):
    exe = tmp_path / "t"
    subprocess.run(["g++", "-std=c++11", "-Wall", str(HERE / "level_core_test.cpp"), "-o", str(exe)], check=True)
    assert subprocess.run([str(exe)], capture_output=True, text=True).stdout.strip() == "OK 16"
