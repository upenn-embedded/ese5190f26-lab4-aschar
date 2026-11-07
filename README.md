# Lab 4 Pong

**GitHub Repository URL:** https://github.com/upenn-embedded/ese5190f26-lab4-aschar

| Team Member Name | Email Address       | GitHub Handle       |
|------------------|---------------------|---------------------|
| Aditri Schar     | aditri@engineering.upenn.edu  | adi3s     |


## Part A
[LCD_GFX.c](lib/LCD_GFX.c)

### (I1)
![Salae SPI display](I1.png)
* MCU is the SPI controller and drives SCK, MOSI
* Channel 0 = SCK, Channel 1 = MOSI, Channel 2 = CS

* SPI mode 0, SCK idles low and MOSI is sampled on the rising edge
* Window is 1×1 pixel at (74, 6), so this is a single LCD_drawPixel call

| Bytes | Meaning |
|-------|---------|
| 0x2A | column address set (command) |
| 0x00 0x4A 0x00 0x4A | start column = 74, end column = 74 |
| 0x2B | row address set (command) |
| 0x00 0x06 0x00 0x06 | start row = 6, end row = 6 |
| 0x2C | memory write (command), pixel color bytes follow |

## Part B
[partb.c](partb.c)

## Part C
[Blynk](lab4_pong_blynk_skeleton/lab4_pong_blynk_skeleton.ino)

## Part D
[partd.c](partd.c)

## Part E
[part e code / main.c](main.c)