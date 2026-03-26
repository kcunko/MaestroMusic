from conan import ConanFile
from conan.tools.files import copy
from conan.tools.cmake import CMake

#CONAN_HOME=/mnt/d/projects/Raspberry/conanhome conan install conanfile.py --build=missing -of=build -pr:b=default -pr:h=arm -c tools.system.package_manager:mode=install
#conan install conanfile.py --build=missing -of=build -pr:b=default -pr:h=arm -c tools.system.package_manager:mode=install

class ServerRecipe(ConanFile):
    settings = "os", "compiler", "build_type", "arch"
    generators = "CMakeToolchain", "CMakeDeps"
    default_options = {}
from conan import ConanFile
from conan.tools.cmake import cmake_layout

#CONAN_HOME=/mnt/d/projects/ARM/ConanHome conan install conanfile.py -pr:b=debug -pr:h=armdebug --build=missing -of=build -c tools.system.package_manager:mode=install
#CONAN_HOME=/mnt/d/projects/ARM/ConanHome conan install conanfile.py -pr:b=default -pr:h=arm --build=missing -of=build -c tools.system.package_manager:mode=install

#CONAN_HOME=/home/pi/.conan2 conan
#CONAN_HOME=/home/pi/.conan2 conan install conanfile.py -pr:b=debug -pr:h=debug --build=missing -of=build -c tools.system.package_manager:mode=install

#WSL:
#CONAN_HOME=/home/kcunko/.conan2 conan install conanfile.py -pr:b=debug -pr:h=debug --build=missing -of=build -c tools.system.package_manager:mode=install

"""
sudo nano /etc/apt/sources.list

Dodati:
#deb [arch=arm64] http://ports.ubuntu.com/ focal main multiverse universe
#deb [arch=arm64] http://ports.ubuntu.com/ focal-security main multiverse universe
#deb [arch=arm64] http://ports.ubuntu.com/ focal-backports main multiverse universe
#deb [arch=arm64] http://ports.ubuntu.com/ focal-updates main multiverse universe

deb [arch=arm64] http://ports.ubuntu.com/ xenial main restricted
deb [arch=arm64] http://ports.ubuntu.com/ xenial-updates main restricted
deb [arch=arm64] http://ports.ubuntu.com/ xenial universe
deb [arch=arm64] http://ports.ubuntu.com/ xenial-updates universe
deb [arch=arm64] http://ports.ubuntu.com/ xenial multiverse
deb [arch=arm64] http://ports.ubuntu.com/ xenial-updates multiverse
deb [arch=arm64] http://ports.ubuntu.com/ xenial-backports main restricted universe multiverse

u shellu startati:
sudo dpkg --print-foreign-architectures
sudo dpkg --add-architecture arm64
sudo dpkg --print-foreign-architectures
"""

class CompressorRecipe(ConanFile):
    settings = "os", "compiler", "build_type", "arch"
    generators = "CMakeToolchain", "CMakeDeps"

    def configure(self):
        # We can control the options of our dependencies based on current options
        self.options["pulseaudio"].with_x11 = False
        self.options["opencv"].with_wayland = False
        self.options["opencv"].shared = False
        self.options["opencv"].with_ffmpeg = True
        self.options["opencv"].with_v4l = True
        #self.options["raylib"].opengl_version = "ES 2.0"
        pass

    def requirements(self):
        #self.requires("raylib/5.0")
        self.requires("opengl/system")
        self.requires("pulseaudio/14.2")
        self.requires("opencv/4.10.0")
        self.requires("openssl/3.3.2")
        self.requires("cryptopp/8.9.0")
        self.requires("boost/1.86.0")
        self.requires("libcurl/8.10.1")
        self.requires("llvm-openmp/18.1.8")
        self.requires("stb/cci.20240531")
        self.requires("vaapi/system")
        self.requires("vdpau/system")
        self.requires("qr-code-generator/1.8.0")

    def build_requirements(self):
        self.tool_requires("cmake/3.22.6")

    def layout(self):
        cmake_layout(self)

    def package_info(self):
        import os
        bin_folder = os.path.join(self.package_folder, "bin/bin")
        self.cpp_info.bindirs = [bin_folder]
        self.buildenv_info.append_path("PATH", bin_folder)

        self.conf_info.define(
            "tools.cmake.cmaketoolchain:system_name", "GENERIC")
        self.conf_info.define(
            "tools.cmake.cmaketoolchain:system_processor", "ARM")
        self.conf_info.define("tools.build.cross_building:can_run", False)
        self.conf_info.define("tools.build:compiler_executables", {
            "c": "arm-none-eabi-gcc",
            "cpp": "arm-none-eabi-g++",
            "asm": "arm-none-eabi-as",
        })

    def requirements(self):
        #self.requires("opencv/4.5.3", options={ "with_ffmpeg": False, "dnn": False, "with_gtk": False })
        self.requires("opencv/4.5.3", options={ "with_ffmpeg": False, "dnn": False })

    def generate(self):
        for dep in self.dependencies.values():
            if dep.cpp_info.libdirs:
                copy(self, "*.so*", dep.cpp_info.libdirs[0], self.build_folder + '/bin')
                copy(self, "*.dll", dep.cpp_info.libdirs[0], self.build_folder + '/bin')

    def build(self):
        cmake = CMake(self, cmake_system_name="Generic")
        cmake.definitions["CMAKE_SYSTEM_NAME"] = "Generic"
        cmake.definitions["CMAKE_SYSTEM_PROCESSOR"] = "arm"
        cmake.definitions["CMAKE_CROSSCOMPILING"] = "TRUE"
        cmake.definitions["CONAN_CMAKE_PROGRAM"] = "C:/Program Files/Microsoft Visual Studio/2022/Community/Common7/IDE/CommonExtensions/Microsoft/CMake/CMake/bin/cmake.exe"
        cmake.definitions["CMAKE_MAKE_PROGRAM"] = "C:/SysGCC/raspberry/bin/make.exe"
        cmake.definitions["CMAKE_C_COMPILER"] = "C:/SysGCC/raspberry/bin/arm-linux-gnueabihf-gcc-12.exe"
        cmake.definitions["CMAKE_CXX_COMPILER"] = "C:/SysGCC/raspberry/bin/arm-linux-gnueabihf-g++.exe"
        cmake.configure()
        cmake.build()
        cmake.install()