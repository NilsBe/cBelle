// rgb(pin, colour): an RGB LED WS2812 at the pin (the ESP32-S3 DevKitC: GPIO 48, some boards 38) shows the colour
// 0xRRGGBB: rgb(48, 0x200000) a dim red, rgb(48, 0) off. The same call as rgb of the console of the ESP32-S31, so
// that a program for both boards is one source: #include "rgb.c" (on the S31 that file is empty).
//
// A WS2812 takes 24 bits (green, red, blue, the high bit first): a 0 is high for 0.35 us, a 1 for 0.7 us, each bit
// 1.25 us; low for more than 50 us takes the colour. The RMT (Remote Control Transceiver) sends such pulses on its
// own: here channel 0, counting the 40 MHz of the crystal (a tick is 25 ns). The registers are those of
// examples/esp32s3/rgb.c, which explains them (ESP32-S3 Technical Reference Manual, "Remote Control Peripheral").

#pragma at 0x40000600
void ets_delay_us(int c_us);                         // a function of the ROM of the S3

unsigned *rgb_system = (unsigned *)0x600C0000;       // SYSTEM: the clocks and resets of the peripherals
unsigned *rgb_rmt = (unsigned *)0x60016000;          // the RMT
unsigned *rgb_ram = (unsigned *)0x60016800;          // the RAM of channel 0
unsigned *rgb_gpio = (unsigned *)0x60004000;         // the GPIO registers
unsigned *rgb_iomux = (unsigned *)0x60009000;        // IO_MUX: the function of each pin
int rgb_pin_set = -1;                                // the pin the RMT drives now (-1: not set up yet)

enum {
    RGB_CH0 = 0x10140,          // channel 0: idle low, DIV_CNT 1, one block of RAM, no carrier
    RGB_BIT0 = 0x248000 + 14,   // 0.35 us high, 0.9 us low (in ticks of 25 ns; bit 15 the level)
    RGB_BIT1 = 0x168000 + 28    // 0.7 us high, 0.55 us low
};

// the clock of the RMT on, a reset, channel 0 for the LED, its signal on the pin
void rgb_setup(int c_pin) {
    rgb_system[0x18 / 4] = rgb_system[0x18 / 4] | (unsigned)512;      // PERIP_CLK_EN0, bit 9: the RMT
    rgb_system[0x20 / 4] = rgb_system[0x20 / 4] | (unsigned)512;      // PERIP_RST_EN0: reset
    rgb_system[0x20 / 4] = rgb_system[0x20 / 4] & ~(unsigned)512;
    rgb_rmt[0xC0 / 4] = 0x8000000B | (unsigned)(1 << 26) | (unsigned)(3 << 24);    // SYS_CONF: the crystal
    rgb_rmt[0x20 / 4] = (unsigned)RGB_CH0;
    rgb_iomux[1 + c_pin] = 0x1800;                       // a GPIO, drive 2
    rgb_gpio[0x554 / 4 + c_pin] = 81 | 1024;             // RMT_SIG_OUT0 on the pad
    if (c_pin < 32)
        rgb_gpio[0x24 / 4] = (unsigned)(1 << c_pin);     // GPIO_ENABLE_W1TS
    else
        rgb_gpio[0x30 / 4] = (unsigned)(1 << (c_pin - 32));
    rgb_pin_set = c_pin;
}

// the colour 0xRRGGBB to the WS2812 at the pin (0 .. 48)
void con_rgb(int c_pin, int c_colour) {
    if (c_pin < 0 || c_pin > 48)
        return;
    if (c_pin != rgb_pin_set)
        rgb_setup(c_pin);
    int c_r = (c_colour >> 16) & 255;
    int c_g = (c_colour >> 8) & 255;
    int c_b = c_colour & 255;
    int c_grb = (c_g << 16) | (c_r << 8) | c_b;
    for (int c_i = 0; c_i < 24; c_i++) {
        if ((c_grb & (0x800000 >> c_i)) != 0)
            rgb_ram[c_i] = (unsigned)RGB_BIT1;
        else
            rgb_ram[c_i] = (unsigned)RGB_BIT0;
    }
    rgb_ram[24] = 0;
    // from the start of the RAM (MEM_RD_RST, APB_MEM_RST), the new settings (CONF_UPDATE), then go (TX_START)
    rgb_rmt[0x20 / 4] = (unsigned)(RGB_CH0 | 6);
    rgb_rmt[0x20 / 4] = (unsigned)RGB_CH0;
    rgb_rmt[0x7C / 4] = 1;
    rgb_rmt[0x20 / 4] = (unsigned)(RGB_CH0 | 0x1000000);
    rgb_rmt[0x20 / 4] = (unsigned)(RGB_CH0 | 1);
    for (int c_t = 0; c_t < 100; c_t++) {               // 24 bits take 30 us
        if ((rgb_rmt[0x70 / 4] & 1) != 0)
            break;
        ets_delay_us(10);
    }
    rgb_rmt[0x7C / 4] = 1;
    ets_delay_us(100);                                   // low for more than 50 us: the LED takes the colour
}
