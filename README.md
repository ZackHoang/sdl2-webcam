# SDL2 Webcam

A simple webcam capturing program using [SDL2](https://wiki.libsdl.org/SDL2/FrontPage) and [V4L2 Linux Kernel API](https://docs.kernel.org/userspace-api/media/index.html)

## Usage

Executable file is already included, all that is left to be done is

```bash
./webcam_t1 <device name> <width> <height>
```

Do remember to check for what resolution your camera support by running

```bash
v4l2-ctl -d /dev/video0 --list-formats-ext
```

If the program receives any resolution that is not supported, undefined behaviours can occur, which, in this case, the rendered output will be broken.
This could be mitigated by perhaps another encoding layer through FFMPEG but I'm currently working on that :/

## Resources

Of course this program isn't at all unique and I've been able to complete this thanks to these guides

- [Markus Folkesson's Capture an image with V4L2](https://www.marcusfolkesson.se/blog/capture-a-picture-with-v4l2/)
- [chendotjs' SDL2 webcam example](https://github.com/chendotjs/Webcam-SDL2)
