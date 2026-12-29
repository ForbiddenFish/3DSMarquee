ifeq ($(strip $(DEVKITARM)),)
$(error Please set DEVKITARM in your environment, e.g. export DEVKITARM=/opt/devkitpro/devkitARM)
endif

export DEVKITPRO ?= $(dir $(patsubst %/,%,$(DEVKITARM)))

-include $(DEVKITARM)/3ds_rules

TARGET          := 3dsmarquee
APP_TITLE       := 3DSMarquee
APP_DESCRIPTION := 3DS status marquee for convention booths, desks and more.
APP_AUTHOR      := Forbidden Fish

CC       := $(DEVKITARM)/bin/arm-none-eabi-gcc
SMDHTOOL := $(DEVKITPRO)/tools/bin/smdhtool
3DSXTOOL := $(DEVKITPRO)/tools/bin/3dsxtool

ARCH    := -march=armv6k -mtune=mpcore -mfloat-abi=hard -mtp=soft
CFLAGS  := -g -Wall -O2 -mword-relocations -ffunction-sections $(ARCH) -I$(DEVKITPRO)/libctru/include
LDFLAGS := -specs=3dsx.specs -g $(ARCH) -Wl,-Map,$(TARGET).map
LIBS    := -L$(DEVKITPRO)/libctru/lib -lctru -lm

OBJS := build/main.o
ICON := icon.png

.PHONY: all clean

all: $(TARGET).3dsx

$(TARGET).3dsx: $(TARGET).elf $(TARGET).smdh
	$(3DSXTOOL) $< $@ --smdh=$(TARGET).smdh

$(TARGET).elf: $(OBJS)
	$(CC) $(LDFLAGS) $^ $(LIBS) -o $@

$(ICON):
	@mkdir -p build
	@hex=$$(awk 'BEGIN { \
	    w = 48; h = 48; \
	    row_bytes = 1 + w * 4; \
	    raw_len = row_bytes * h; \
	    s1 = 1; s2 = 0; \
	    for (i = 0; i < raw_len; i++) { \
	        col = i % row_bytes; \
	        if (col == 0) b = 0; \
	        else if ((col - 1) % 4 == 0) b = 25; \
	        else if ((col - 1) % 4 == 1) b = 40; \
	        else if ((col - 1) % 4 == 2) b = 70; \
	        else b = 255; \
	        raw[i] = b; \
	        s1 = (s1 + b) % 65521; \
	        s2 = (s2 + s1) % 65521; \
	    } \
	    adler = s2 * 65536 + s1; \
	    sig = "89504e470d0a1a0a"; \
	    ihdr = sprintf("%08x%08x0806000000", w, h); \
	    idat_data = sprintf("780101%02x%02x%02x%02x", raw_len % 256, int(raw_len / 256) % 256, (65535 - raw_len) % 256, int((65535 - raw_len) / 256) % 256); \
	    for (i = 0; i < raw_len; i++) idat_data = idat_data sprintf("%02x", raw[i]); \
	    idat_data = idat_data sprintf("%08x", adler); \
	    printf "%s%s%s%s", sig, chunk_hex("49484452", ihdr), chunk_hex("49444154", idat_data), chunk_hex("49454e44", ""); \
	} \
	function chunk_hex(ctype_hex, data_hex,   dlen, crc) { \
	    dlen = length(data_hex) / 2; \
	    crc = crc32_hex(ctype_hex data_hex); \
	    return sprintf("%08x%s%s%08x", dlen, ctype_hex, data_hex, crc); \
	} \
	function crc32_hex(hstr,   c, n, i, bval, k, bit) { \
	    c = 4294967295; \
	    n = length(hstr); \
	    for (i = 1; i < n; i += 2) { \
	        bval = hex2dec(substr(hstr, i, 2)); \
	        c = xor32(c, bval); \
	        for (k = 0; k < 8; k++) { \
	            bit = c % 2; \
	            c = int(c / 2); \
	            if (bit == 1) c = xor32(c, 3988292384); \
	        } \
	    } \
	    return xor32(c, 4294967295); \
	} \
	function xor32(a, b,   res, bit_place, av, bv) { \
	    res = 0; bit_place = 1; \
	    while (a > 0 || b > 0) { \
	        av = a % 2; bv = b % 2; \
	        if (av != bv) res += bit_place; \
	        a = int(a / 2); b = int(b / 2); \
	        bit_place *= 2; \
	    } \
	    return res; \
	} \
	function hex2dec(hs,   i, v, ch, d) { \
	    v = 0; \
	    for (i = 1; i <= length(hs); i++) { \
	        ch = substr(hs, i, 1); \
	        if (ch >= "0" && ch <= "9") d = ch + 0; \
	        else if (ch >= "a" && ch <= "f") d = 10 + index("abcdef", ch) - 1; \
	        else if (ch >= "A" && ch <= "F") d = 10 + index("ABCDEF", ch) - 1; \
	        else d = 0; \
	        v = v * 16 + d; \
	    } \
	    return v; \
	}') && \
	printf "$$(printf '%s' "$$hex" | sed 's/../\\x&/g')" > $(ICON)

$(TARGET).smdh: $(ICON)
	$(SMDHTOOL) --create "$(APP_TITLE)" "$(APP_DESCRIPTION)" "$(APP_AUTHOR)" $(ICON) $@

build/%.o: source/%.c
	@mkdir -p build
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -rf build $(TARGET).elf $(TARGET).3dsx $(TARGET).smdh $(TARGET).map
