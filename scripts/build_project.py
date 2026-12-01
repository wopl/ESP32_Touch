#!/usr/bin/env python3
# #############################################################################
# ##                                                                         ##
# ## build_project.py                        (c) Wolfram Plettscher 12/2026 ##
# ##                                                                         ##
# #############################################################################

import os
import sys
import subprocess

# Set the project directory
project_dir = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
os.chdir(project_dir)

print(f"Building project in: {project_dir}")

# Try to find idf.py in various locations
idf_py_paths = [
    # Look in common VS Code extension locations
    os.path.expanduser("~/.vscode/extensions/espressif.esp-idf-extension*/esp-idf/tools/idf.py"),
    # Look in common install locations
    "C:/tools/esp-idf/tools/idf.py",
    "C:/espressif/esp-idf/tools/idf.py",
    os.path.expanduser("~/esp-idf/tools/idf.py"),
]

# Try using idf.py directly if it's in PATH
try:
    result = subprocess.run([sys.executable, "-m", "pip", "show", "esp-idf"], 
                          capture_output=True, text=True)
    if result.returncode == 0:
        print("esp-idf pip package found")
        # Try to get the path
        for line in result.stdout.split('\n'):
            if line.startswith('Location:'):
                esp_idf_location = line.split(':')[1].strip()
                idf_py = os.path.join(esp_idf_location, "esp_idf", "tools", "idf.py")
                if os.path.exists(idf_py):
                    print(f"Found idf.py at: {idf_py}")
                    sys.path.insert(0, esp_idf_location)
except:
    pass

# Try direct import
try:
    import esp_idf
    print(f"esp-idf module found")
except:
    print("esp-idf module not found, will try command line")

# Try to build using cmake directly since we have cmake
print("\nAttempting to build with cmake...")
print("=" * 60)

# CMake build
cmake_commands = [
    # Configure phase (might need toolchain)
    ["cmake", "-B", "build", "-DCMAKE_TOOLCHAIN_FILE=C:/Users/Plettscher/.espressif/tools/cmake/cmake-3.24.0-windows-x86_64/bin/cmake.exe"],
]

# Just try to build incrementally
build_cmd = ["cmake", "--build", "build", "--config", "Release"]

print(f"Running: {' '.join(build_cmd)}")
result = subprocess.run(build_cmd, cwd=project_dir)
sys.exit(result.returncode)
