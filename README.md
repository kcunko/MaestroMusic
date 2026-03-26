# Maestro
Small boat security and navigation system

## Installation 
1) Install v4l2 loopback adapter and ffmpeg for camera simulation
2) sudo pip3 install conan
   3) Build requirements:
   
   sudo CONAN_HOME=<your users connan home> conan install conanfile.py -pr:b=debug -pr:h=debug --build=missing -of=build -c tools.system.package_manager:mode=install
   
   RPI:
   sudo CONAN_HOME=/home/pi/.conan2 conan install conanfile.py -pr:b=debug -pr:h=debug --build=missing -of=build -c tools.system.package_manager:mode=install

## Enabling camera in WSL2
1) Install camera support in WSL2 (recompile kernel):
   
    https://github.com/PINTO0309/wsl2_linux_kernel_usbcam_enable_conf
   
2) bind and attach camera using PowerShell (as admin)
   
    usbipd bind --busid 2-6<br/>
    usbipd attach --wsl --busid 2-6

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

    *v4l2-ctl -d /dev/video0 --set-ctrl vertical_flip=1 --set-ctrl horizontal_flip=1*

    *dmesg*
    *sudo modprobe bcm2835-v4l2*
    *lsmod*
    
    *rpicam--hello*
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
