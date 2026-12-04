# snok
A stupid minimal snake game for the PET demonstrating custom screen modes and CRTC scrolling

## What?

It's snake! Except with four-dimensional scrolling!

This is a clone of a game I faintly remember from the 1980s on the BBC Micro which used the same trick to allow 2D scrolling in about five lines of BASIC. Except, like, in colour.

## Why?

I haven't seen CRTC tricks being used much on the PET, and was bored, so I wanted to see if it worked. It works fine, at
least in an emulator.

The normal PET 4032 screen is 40x25, which doesn't quite use all the 1kB of video RAM, meaning that smooth scrolling
won't work (it won't wrap around seamlessly at the end of video RAM). This also uses a 32x32 custom screen mode to
exactly fill the video RAM, and demonstrates that it works fine.

One wrinkle is that 32 rows is actually a bit more than the PET wants to display. In text mode, the eight-scanline rows
have two blank scanlines inserted between them, for a total of 10. This makes $$25*10 = 250$$ scanlines. (In graphics
mode, it's $$25*8 = 200$$. Bah.) We want graphics, so we turn off the gap, but this gives us $$32*8 = 256$$, which is a
bit much (on VICE, the bottom row gets clipped). To compensate for this each row only displays seven scanlines, for a
total of $$32*7 = 224$$. Provided you don't use characters with descenders you'll never notice.

The program itself is written in the most boring C ever, and is compiled with llvm-mos. It should work on any 4000
series PET. Sadly, not the 8000 series (the same trick will work, but because there's twice the horizontal resolution it
would need a different game implementation). (Maybe if I'm bored enough.)

## AI

I did spend a lot of time talking to one about the CRTC, but I wrote all the code by smashing my meat flaps against the
keyboard.

## Who?

I am David Given, a.k.a. [Poking Technology](https://www.youtube.com/@hjalfi) on
Youtube. You might be interested in some of my other PET hacks, such as the
[ptracker](https://cowlark.com/ptracker/) 3½-channel music tracker. You might
like to [look at my website](https://cowlark.com). There may or may not be
anything interesting there.