#include <SDL2/SDL.h>
#include <SDL2/SDL_render.h>
#include <SDL2/SDL_video.h>
#include <errno.h>
#include <fcntl.h>
#include <linux/videodev2.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <unistd.h>

#define NBUF 3
#define TITLE "Open Window"

struct Screen {
  SDL_Window *window;
  SDL_Renderer *renderer;
  SDL_Rect *rect;
  SDL_Texture *texture;
};

void sdl_cleanup(struct Screen *screen, int exit_status) {
  SDL_DestroyTexture(screen->texture);
  SDL_DestroyRenderer(screen->renderer);
  SDL_DestroyWindow(screen->window);
  SDL_Quit();
  exit(exit_status);
}

bool sdl_init(struct Screen *screen, int width, int height) {
  if (SDL_Init(SDL_INIT_VIDEO) != 0) {
    fprintf(stderr, "Failed to init SDL: %s\n", SDL_GetError());
    return true;
  }
  screen->window = SDL_CreateWindow(TITLE, SDL_WINDOWPOS_CENTERED,
                                    SDL_WINDOWPOS_CENTERED, width, height, 0);

  if (!screen->window) {
    fprintf(stderr, "Failed to create window: %s\n", SDL_GetError());
    return true;
  }

  screen->renderer = SDL_CreateRenderer(screen->window, -1, 0);
  if (!screen->renderer) {
    fprintf(stderr, "Failed to create renderer: %s\n", SDL_GetError());
    return true;
  }

  screen->texture =
      SDL_CreateTexture(screen->renderer, SDL_PIXELFORMAT_YUY2,
                        SDL_TEXTUREACCESS_STREAMING, width, height);

  return false;
}

int query_caps(int fd) {
  struct v4l2_capability cap;

  if (-1 == ioctl(fd, VIDIOC_QUERYCAP, &cap)) {
    perror("Query capabilites");
    return 1;
  }
  return 0;
}

int set_format(int fd, int width, int height) {
  struct v4l2_format format = {0};
  format.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
  format.fmt.pix.width = width;
  format.fmt.pix.height = height;
  format.fmt.pix.pixelformat = V4L2_PIX_FMT_YUYV;
  format.fmt.pix.field = V4L2_FIELD_NONE;

  int res = ioctl(fd, VIDIOC_S_FMT, &format);
  if (res == -1) {
    perror("Could not set format");
    exit(EXIT_FAILURE);
  }

  return res;
}

int request_buffer(int fd, int count) {
  struct v4l2_requestbuffers req = {0};
  req.count = count;
  req.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
  req.memory = V4L2_MEMORY_MMAP;

  if (ioctl(fd, VIDIOC_REQBUFS, &req) == -1) {
    perror("Requesting Buffer");
    exit(EXIT_FAILURE);
  }

  return req.count;
}

int query_buffer(int fd, int index, unsigned char **buffer) {
  struct v4l2_buffer buf = {0};
  buf.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
  buf.memory = V4L2_MEMORY_MMAP;
  buf.index = index;

  if (ioctl(fd, VIDIOC_QUERYBUF, &buf) == -1) {
    perror("Could not query buffer");
    exit(EXIT_FAILURE);
  }

  *buffer = (u_int8_t *)mmap(NULL, buf.length, PROT_READ | PROT_WRITE,
                             MAP_SHARED, fd, buf.m.offset);
  return buf.length;
}

int queue_buffer(int fd, int index) {
  struct v4l2_buffer bufd = {0};
  bufd.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
  bufd.memory = V4L2_MEMORY_MMAP;
  bufd.index = index;

  if (ioctl(fd, VIDIOC_QBUF, &bufd) == -1) {
    perror("Queue Buffer");
    exit(EXIT_FAILURE);
  }

  return bufd.bytesused;
}

int start_streaming(int fd) {
  unsigned int type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
  if (ioctl(fd, VIDIOC_STREAMON, &type) == -1) {
    perror("VIDIOC_STREAMON");
    exit(EXIT_FAILURE);
  }

  return 0;
}

int dequeue_buffer(int fd) {
  struct v4l2_buffer bufd = {0};
  bufd.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
  bufd.memory = V4L2_MEMORY_MMAP;
  bufd.index = 0;

  if (ioctl(fd, VIDIOC_DQBUF, &bufd) == -1) {
    perror("DeQueue Buffer");
    exit(EXIT_FAILURE);
  }

  return bufd.index;
}

int stop_streaming(int fd) {
  unsigned int type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
  if (ioctl(fd, VIDIOC_STREAMOFF, &type) == -1) {
    perror("VIDIOC_STREAMON");
    exit(EXIT_FAILURE);
  }

  return 0;
}

int main(int argc, char *argv[]) {
  if (argc == 4) {
    int width = atoi(argv[2]);
    int height = atoi(argv[3]);

    struct Screen screen = {
        .window = NULL,
        .renderer = NULL,
    };

    // 1. Init SDL and open camera
    if (sdl_init(&screen, width, height)) {
      sdl_cleanup(&screen, EXIT_FAILURE);
      exit(1);
    }

    unsigned char *buffer[NBUF];
    int size;
    int index;
    int nbufs;
    int fd = open(argv[1], O_RDWR);

    // 2. Query capabitilies
    query_caps(fd);

    // 3. Set format
    set_format(fd, width, height);

    // 4. Request buffer
    nbufs = request_buffer(fd, NBUF);
    if (nbufs > NBUF) {
      fprintf(stderr, "Increase NBUF to at least %i\n", nbufs);
      exit(EXIT_FAILURE);
    }

    // 5. Query and queue buffer
    for (int i = 0; i < NBUF; i++) {
      size = query_buffer(fd, i, &buffer[i]);
      queue_buffer(fd, i);
    }

    // 6. Start stream
    start_streaming(fd);

    while (true) {
      SDL_Event event;
      while (SDL_PollEvent(&event)) {
        switch (event.type) {
        case SDL_QUIT: {
          sdl_cleanup(&screen, EXIT_SUCCESS);
          break;
        }

        case SDL_KEYDOWN: {
          switch (event.key.keysym.scancode) {

          case SDL_SCANCODE_ESCAPE: {
            sdl_cleanup(&screen, EXIT_SUCCESS);
            break;
          }

          default: {
            break;
          }
          }

        default: {
          break;
        }
        }
        }
      }
      fd_set fds;
      FD_ZERO(&fds);
      FD_SET(fd, &fds);
      struct timeval tv = {0};
      tv.tv_sec = 2;
      int r = select(fd + 1, &fds, NULL, NULL, &tv);
      if (-1 == r) {
        perror("Waiting for Frame");
        exit(1);
      }
      index = dequeue_buffer(fd);
      SDL_UpdateTexture(screen.texture, NULL, buffer[index], width * 2);
      SDL_RenderClear(screen.renderer);
      SDL_RenderCopy(screen.renderer, screen.texture, NULL, NULL);
      SDL_RenderPresent(screen.renderer);
      queue_buffer(fd, index);
    }

    // 7. Stop stream
    for (int i = 0; i < NBUF; i++) {
      munmap(buffer[i], size);
    }
    stop_streaming(fd);
    close(fd);

    // 9. Clean up
    sdl_cleanup(&screen, EXIT_SUCCESS);
  } else {
    printf("Usage: webcam_t1 <device> <resolution(WxH)>");
    return 1;
  }
  return 0;
}