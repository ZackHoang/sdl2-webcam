# SDL2 Webcam

A simple webcam capturing program using [SDL2](https://wiki.libsdl.org/SDL2/FrontPage), [V4L2 Linux Kernel API](https://docs.kernel.org/userspace-api/media/index.html) and [libyuv](https://chromium.googlesource.com/libyuv/libyuv/)

## Demo

![Demo](./demo.gif)

## Usage

Assuming GCC is used:

```bash
gcc webcam_t1_sdl.c -o webcam_t1_sdl -lSDL2main -lSDL2 -lyuv
```

And then:

```bash
./webcam_t1_sdl <device_name> <jpeg_or_yuv> <width> <height>
```

Do remember to check for what resolution your camera support by running

```bash
v4l2-ctl -d /dev/video0 --list-formats-ext
```

If the program receives any resolution that is not supported, undefined behaviours can occur, which, in this case, the rendered output will be broken.

## Resources

Of course this program isn't at all unique and I've been able to complete this thanks to these guides

- [Markus Folkesson's Capture an image with V4L2](https://www.marcusfolkesson.se/blog/capture-a-picture-with-v4l2/)
- [chendotjs' SDL2 webcam example](https://github.com/chendotjs/Webcam-SDL2)
- ChatGPT (Yes I was too comfy with the beautiful docs provided by the JavaScript ecosystem that having to read through plain text files or long fully functional demo programs are kinda hard still for me lol
