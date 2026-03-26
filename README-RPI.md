# Maestro
Small boat security and navigation system

##############################################################
#WIFI
nmcli radio wifi on
nmcli device wifi rescan
nmcli device wifi connect "Pajcek" password "pass"
nmcli device wifi connect "Pajcek" --ask
nmcli connection show "Pajcek"
nmcli con down "Pajcek" - turn off
nmcli device wifi connections

sudo systemctl disable NetworkManager-wait-online.service

##############################################################
#DEV dio
pi user
sudo apt install cmake gdb
sudo python3 -m pip install conan --break-system-packages
PATH=$PATH:/home/pi/.local/bin staviti u .bashrc root i pi usera
conan profile detect (sa pi userom)
sudo CONAN_HOME=/home/pi/.conan2 conan profile detect
kreirati debug profil
sudo CONAN_HOME=/home/pi/.conan2 conan install conanfile.py -pr:b=debug -pr:h=debug --build=missing -of=build -c tools.system.package_manager:mode=install

git clone https://github.com/raysan5/raylib.git
sudo apt-get install libdrm-dev libegl1-mesa-dev libgles2-mesa-dev libgbm-dev 

sudo apt install v4l-utils rpicam-apps

##############################################################
#camera config

#rpi4:
start_x=1
gpu_mem=128
#camera_auto_detect=1

#rpi5:
https://gist.github.com/advait-0/0d514a9c4328a28a29b52b297d555c43  (libcamera backend)

config.txt:
gpu_mem=128
camera_auto_detect=1

#############################################################
https://github.com/raysan5/raylib/wiki/Install-and-configure-Touchscreen-Drivers-(RPi)#contract-with-raylib
RPI5 USB Touch fix:
u fajlu /raylib/src/platforms/rcore_drm.c
iza "ConfigureEvdevDevice(path);" staviti "break;" tako da koristi samo prvi mouse device
i prekompajlirati raylib

#############################################################
Install libcamera:
git clone https://git.libcamera.org/libcamera/libcamera.git
cd libcamera
meson setup build
ninja -C build install `

Install OpenCV:
conan list ffmpeg/4.4.4:* 
conan cache path --folder build ffmpeg/4.4.4:<packegeid> - da ti gdje je folder od ffmpega
conan cache path --folder source ffmpeg/4.4.4
conan cache path --folder export_source ffmpeg/4.4.4
git clone https://github.com/advait-0/opencv.git
cd opencv
git checkout libcamera-backend
mkdir build && cd build
cmake -D CMAKE_BUILD_TYPE=DEBUG \
-D CMAKE_INSTALL_PREFIX=/usr/local \
-D WITH_LIBCAMERA=ON \
-D WITH_OPUS=OFF \
-D WITH_LIBDRM=ON \
-D WITH_LIB264=ON \
-D WITH_LIB265=ON \
-D WITH_LIBVPX=ON \
-D WITH_LIBALSA=ON \
-D WITH_PULSE=ON \
-D WITH_FFMPEG=ON \
-D HAVE_FFMPEG=ON \
-D FFMPEG_LIBDIR=~/ThirdParty/ffmpeg \
-D BUILD_opencv_apps=OFF \
-D BUILD_opencv_python2=OFF \
-D BUILD_SHARED_LIBS=OFF \
-D OPENCV_GENERATE_PKGCONFIG=ON ..



make -j4
sudo make install

#test:
rpicam--hello


## Installation 
1) Install v4l2 loopback adapter and ffmpeg for camera simulation
2) sudo pip3 install conan
   3) Build requirements:
   
   sudo CONAN_HOME=<your users connan home> conan install conanfile.py -pr:b=debug -pr:h=debug --build=missing -of=build -c tools.system.package_manager:mode=install
   
   RPI:
   sudo CONAN_HOME=/home/pi/.conan2 conan install conanfile.py -pr:b=debug -pr:h=debug --build=missing -of=build -c tools.system.package_manager:mode=install

## RPI4 configuration
1) add to /boot/firmware/config.txt

    *start_x=1*<br/>
    *dtoverlay=vc4-kms-v3d*<br/>
    *max_framebuffers=2*

2) after reboot try:

    *vcgencmd get_camera*

    it was to return:

    *supported=1 detected=1, libcamera interfaces=0*
   
3) you can use following camera debugging:

    DISPLAY=:0 libcamera-hello

    *v4l2-ctl -d /dev/video0 --set-ctrl vertical_flip=1 --set-ctrl horizontal_flip=1*

    *dmesg*
    *sudo modprobe bcm2835-v4l2*
    *lsmod*
    
    *rpicam-hello*
    *rpicam-vid*
    
    *libcamera-hello*
    *libcamera-vid*
    
    *v4l2-ctl --device /dev/video0 --list-formats-ext*
    *v4l2-ctl --list-devices*

    *media-ctl -p*

##Startup:
DISPLAY=:0 ./Maestro
DISPLAY=:1 ./Maestro
SDL_VIDEODRIVER=wayland DISPLAY=:0 ./Maestro
LIBGL_ALWAYS_SOFTWARE=1 DISPLAY=:0./Maestro
MESA_GL_VERSION_OVERRIDE=4.5 DISPLAY=:0 ./Maestro
