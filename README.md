Inspired by the video from Valigo:
https://www.youtube.com/watch?v=VimRMCz01xA

Watching this video I got the idea to replicate his code but using Wayland instead of X11.

I'm not an expert by any stretch of the imagination, this is just for my own learning purposes and to satisfy my own curiosity.

It was built without SDL, GLFW, etc... Talking directly to the Wayland compositor via the wire protocol.

Other than the video, some of the learning materials used were the Wayland book: (https://wayland-book.com/introduction.html), and the Wayland and xdg XML protocol definitions found here: https://cgit.freedesktop.org/wayland/wayland/tree/protocol/wayland.xml?__goaway_challenge=meta-refresh&__goaway_id=1d1359c795c37b5ea41490c46d766de3&__goaway_referer=https%3A%2F%2Fsearch.brave.com%2F and https://cgit.freedesktop.org/wayland/wayland-protocols/tree/stable/xdg-shell/xdg-shell.xml.

For now, this code only works on a Linux machine using a Wayland Compositor (duh), to compile it run:

gcc main.c platform/xdg_protocol.c -o main -lEGL -lwayland-client -lwayland-egl

And run it with:

WAYLAND_DEBUG=1 ./main

The WAYLAND_DEBUG inline variable is optional for some extra goodies of info, was useful for my studies.

For now the implementation is incomplete.