from conan import ConanFile
from conan.tools.cmake import cmake_layout

#CONAN_HOME=/mnt/d/projects/ARM/ConanHome conan install conanfile.py -pr:b=debug -pr:h=armdebug --build=missing -of=build -c tools.system.package_manager:mode=install
#CONAN_HOME=/mnt/d/projects/ARM/ConanHome conan install conanfile.py -pr:b=default -pr:h=arm --build=missing -of=build -c tools.system.package_manager:mode=install

#CONAN_HOME=/home/pi/.conan2 conan
#CONAN_HOME=/home/pi/.conan2 conan install conanfile.py -pr:b=debug -pr:h=debug --build=missing -of=build -c tools.system.package_manager:mode=install

#WSL:
#CONAN_HOME=/home/kcunko/.conan2 conan install conanfile.py -pr:b=debug -pr:h=debug --build=missing -of=build -c tools.system.package_manager:mode=install

#WINDOWS:
#conan install conanfile.py -pr:b=debug -pr:h=debug --build=missing -of=build -c tools.system.package_manager:mode=install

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
        self.options["opencv"].with_wayland = False
        self.options["opencv"].shared = False
        self.options["opencv"].with_ffmpeg = True
        self.options["opencv"].with_v4l = True
        #self.options["raylib"].opengl_version = "ES 2.0"
        pass

    def requirements(self):
        self.requires("raylib/5.0")
        self.requires("opengl/system")
        #self.requires("pulseaudio/14.2")
        self.requires("opencv/4.10.0")
        self.requires("openssl/3.3.2")
        self.requires("cryptopp/8.9.0")
        self.requires("boost/1.86.0")
        self.requires("libcurl/8.10.1")
        #self.requires("llvm-openmp/18.1.8")
        #self.requires("stb/cci.20240531")
        #self.requires("vaapi/system")
        #self.requires("vdpau/system")
        self.requires("qr-code-generator/1.8.0")

    def build_requirements(self):
        self.tool_requires("cmake/3.22.6")

    def layout(self):
        cmake_layout(self)
