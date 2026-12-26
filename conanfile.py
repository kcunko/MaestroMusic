from conan import ConanFile
from conan.tools.cmake import cmake_layout

##################################################################
# treba instalirati https://github.com/llvm/llvm-project/releases
##################################################################

class ExampleRecipe(ConanFile):
    settings = "os", "compiler", "build_type", "arch"
    generators = "CMakeDeps", "CMakeToolchain"

    def configure(self):
        # We can control the options of our dependencies based on current options
        #self.options["boost"].header_only = True
        pass

    def requirements(self):
        self.requires("raylib/5.5")
        self.requires("boost/1.88.0")
        self.requires("miniaudio/0.11.22")
        self.requires("stb/cci.20240531")
        self.requires("openssl/3.5.10")
        self.requires("zlib/1.3")
        self.requires("cryptopp/8.9.0")
        self.requires("opencv/4.14.0")
        self.requires("ffmpeg/7.1.5")
        self.requires("libcurl/8.23.0")
        self.requires("libarchive/3.8.7", options={"with_lzma": True, "with_zlib": True, "with_iconv": False})
        self.requires("qr-code-generator/1.8.0")
        self.requires("lunasvg/3.5.0", options={"shared": False})
        #self.requires("pdfium/95.0.4629")

    def layout(self):
        cmake_layout(self)
