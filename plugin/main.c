/*
  Portable Ops PPSSPP plugin.

  One PRX for Metal Gear Solid: Portable Ops (US/EU/JP):
    - right-stick camera and analog stalking
    - D-pad quick equip
    - skip logo screens and the opening movie
    - gameplay-only 60 FPS is supplied separately as CwCheat files

  The region is read from disc0:/PSP_GAME/PARAM.SFO and the engine addresses
  are chosen at runtime. Mod options are read from
  ms0:/PSP/PLUGINS/PortableOpsPPSSPP/config.ini.

  Right-stick camera based on Remastered Controls by TheFloW (GPLv3) and its
  PPSSPP port by Kethen (GPLv3). Quick equip and startup skip are ports of
  Portable Ops Native's hooks (MIT).

  SPDX-License-Identifier: GPL-3.0-or-later
*/

#include <pspsdk.h>
#include <pspkernel.h>
#include <pspctrl.h>
#include <pspiofilemgr.h>
#include <pspmodulemgr.h>
#include <pspsysmem.h>

#include <string.h>

PSP_MODULE_INFO("PortableOpsPPSSPP", 0x1007, 1, 0);

#define MAKE_JUMP(a, f) _sw(0x08000000 | (((u32)(f) & 0x0FFFFFFC) >> 2), a)

#define HIJACK_FUNCTION(a, f, ptr)                                                                                   \
    {                                                                                                                \
        u32 _func_ = a;                                                                                              \
        static u32 patch_buffer[3];                                                                                  \
        _sw(_lw(_func_), (u32)patch_buffer);                                                                         \
        _sw(_lw(_func_ + 4), (u32)patch_buffer + 8);                                                                 \
        MAKE_JUMP((u32)patch_buffer + 4, _func_ + 8);                                                                \
        _sw(0x08000000 | (((u32)(f) >> 2) & 0x03FFFFFF), _func_);                                                    \
        _sw(0, _func_ + 4);                                                                                          \
        ptr = (void *)patch_buffer;                                                                                  \
    }

#define GAME_MEMORY_BEGIN 0x08800000u
#define GAME_MEMORY_END 0x0A000000u
#define K_SLOT_MASKS 0x84u, 0x90u, 0x88u, 0x8Cu
#define K_DROP_MASK 0x68u
#define K_SEND_MASK 0xA4u
#define K_DELIVERY 0x10000u
#define K_NONE 0xFFFFFFFFu
#define K_LOGO_UPDATE_SHAPE 0x27bdfff0u, 0xafb00000u, 0xafbf0004u, 0x8c820058u

typedef enum Region { REGION_UNKNOWN, REGION_US, REGION_EU, REGION_JP } Region;

struct Options {
    int right_stick_camera;
    int analog_stalking;
    int quick_equip;
    int skip_logos;
    int skip_opening_movie;
};

static struct Options options = {1, 1, 1, 1, 1};

struct Addresses {
    u32 pad_update, pad, wheel, settings, player;
    u32 blocked, choose, refresh, show, drop, send, ability, sound;
    u32 refused;
    u32 call_procedure, bank;
    int bank_is_pointer;
    u32 returned, title_procedure;
    u32 logo_update, logo_first, logo_done;
};

static Region region = REGION_UNKNOWN;
static struct Addresses at;
static int address_ready;

static volatile int controls_installed;
static volatile int pad_update_installed;
static volatile int call_procedure_installed;
static u32 scanned_stage_id;
static u32 scanned_stage_base;

static int key_is(const char *text, int length, const char *key) {
    const int n = (int)strlen(key);
    return length == n && memcmp(text, key, (size_t)n) == 0;
}

static void load_options(void) {
    int fd = sceIoOpen("ms0:/PSP/PLUGINS/PortableOpsPPSSPP/config.ini", PSP_O_RDONLY, 0);
    if (fd >= 0) {
        static char buffer[1024];
        const int length = sceIoRead(fd, buffer, sizeof(buffer));
        sceIoClose(fd);
        if (length > 0) {
            int position = 0;
            while (position < length) {
                int line_end = position;
                while (line_end < length && buffer[line_end] != '\n' && buffer[line_end] != '\r') ++line_end;

                int start = position;
                while (start < line_end && (buffer[start] == ' ' || buffer[start] == '\t')) ++start;
                if (start < line_end && buffer[start] != '#' && buffer[start] != ';' && buffer[start] != '[') {
                    int equals = start;
                    while (equals < line_end && buffer[equals] != '=') ++equals;
                    if (equals < line_end) {
                        int key_end = equals;
                        while (key_end > start && (buffer[key_end - 1] == ' ' || buffer[key_end - 1] == '\t'))
                            --key_end;
                        int value_start = equals + 1;
                        while (value_start < line_end &&
                               (buffer[value_start] == ' ' || buffer[value_start] == '\t'))
                            ++value_start;
                        int value_end = line_end;
                        while (value_end > value_start &&
                               (buffer[value_end - 1] == ' ' || buffer[value_end - 1] == '\t'))
                            --value_end;
                        const int value = value_end > value_start &&
                                                  (buffer[value_start] == '1' || buffer[value_start] == 'y' ||
                                                   buffer[value_start] == 'Y' || buffer[value_start] == 't' ||
                                                   buffer[value_start] == 'T')
                                              ? 1
                                              : 0;
                        const int key_length = key_end - start;
                        if (key_is(buffer + start, key_length, "right_stick_camera"))
                            options.right_stick_camera = value;
                        else if (key_is(buffer + start, key_length, "analog_stalking"))
                            options.analog_stalking = value;
                        else if (key_is(buffer + start, key_length, "quick_equip"))
                            options.quick_equip = value;
                        else if (key_is(buffer + start, key_length, "skip_logos"))
                            options.skip_logos = value;
                        else if (key_is(buffer + start, key_length, "skip_opening_movie"))
                            options.skip_opening_movie = value;
                    }
                }

                position = line_end;
                while (position < length && (buffer[position] == '\n' || buffer[position] == '\r')) ++position;
            }
        }
    }
    sceKernelPrintf("PortableOpsPPSSPP: config camera=%d stalk=%d quick_equip=%d skip_logos=%d skip_movie=%d\n",
                    options.right_stick_camera, options.analog_stalking, options.quick_equip, options.skip_logos,
                    options.skip_opening_movie);
}

static inline int game_range(u32 address, u32 size) {
    return address >= GAME_MEMORY_BEGIN && address < GAME_MEMORY_END && size <= GAME_MEMORY_END - address;
}

static inline u32 game_lw(u32 address) {
    return game_range(address, 4u) ? *(volatile u32 *)address : 0u;
}

static inline u32 game_lhu(u32 address) {
    return game_range(address, 2u) ? *(volatile u16 *)address : 0u;
}

static inline void game_sw(u32 address, u32 value) {
    if (game_range(address, 4u)) *(volatile u32 *)address = value;
}

/* ---------------------------------------------------------------------- */
/* Region detection and address tables                                    */
/* ---------------------------------------------------------------------- */

static const char *region_name(Region r) {
    switch (r) {
    case REGION_US: return "US";
    case REGION_EU: return "EU";
    case REGION_JP: return "JP";
    default: return "unknown";
    }
}

static int buffer_contains(const char *buffer, int length, const char *needle) {
    const int n = (int)strlen(needle);
    if (n == 0 || length < n) return 0;
    for (int i = 0; i + n <= length; ++i)
        if (buffer[i] == needle[0] && memcmp(buffer + i, needle, (size_t)n) == 0) return 1;
    return 0;
}

static Region detect_region(void) {
    static char buffer[4096];
    int fd = sceIoOpen("disc0:/PSP_GAME/PARAM.SFO", PSP_O_RDONLY, 0);
    if (fd < 0) return REGION_UNKNOWN;
    const int length = sceIoRead(fd, buffer, sizeof(buffer));
    sceIoClose(fd);
    if (length <= 0) return REGION_UNKNOWN;
    if (buffer_contains(buffer, length, "ULUS10202")) return REGION_US;
    if (buffer_contains(buffer, length, "ULES00645")) return REGION_EU;
    if (buffer_contains(buffer, length, "ULJM05193")) return REGION_JP;
    return REGION_UNKNOWN;
}

static void configure_region(Region r) {
    if (r == REGION_US) {
        at = (struct Addresses){
            .pad_update = 0x08840E30u, .pad = 0x08A793DCu, .wheel = 0x08A4E87Cu,
            .settings = 0x089F51D0u, .player = 0x08AFB060u,
            .blocked = 0x08894C04u, .choose = 0x08897150u, .refresh = 0x08895768u,
            .show = 0x08898B7Cu, .drop = 0x08897970u, .send = 0x08897D0Cu,
            .ability = 0x088D2624u, .sound = 0x08811C7Cu, .refused = 0x153u,
            .call_procedure = 0x08841F48u, .bank = 0x08A24CD8u, .bank_is_pointer = 0,
            .returned = 0x120u, .title_procedure = 232u,
            .logo_update = 0x2F058u, .logo_first = 0x2EF78u, .logo_done = 0x2EDDCu,
        };
    } else if (r == REGION_EU) {
        at = (struct Addresses){
            .pad_update = 0x08842130u, .pad = 0x08A6E68Cu, .wheel = 0x08A43B80u,
            .settings = 0x089FDE14u, .player = 0x08B05370u,
            .blocked = 0x08896DC8u, .choose = 0x08899360u, .refresh = 0x0889792Cu,
            .show = 0x0889ADA0u, .drop = 0x08899B80u, .send = 0x08899F1Cu,
            .ability = 0x088D4FC4u, .sound = 0x08811F98u, .refused = 0x153u,
            .call_procedure = 0x08843248u, .bank = 0x089FDE1Cu, .bank_is_pointer = 1,
            .returned = 0x178u, .title_procedure = 235u,
            .logo_update = 0x30618u, .logo_first = 0x30538u, .logo_done = 0x3039Cu,
        };
    } else if (r == REGION_JP) {
        at = (struct Addresses){
            .pad_update = 0x08840E04u, .pad = 0x08A7949Cu, .wheel = 0x08A4E93Cu,
            .settings = 0x089F5290u, .player = 0x08AFB120u,
            .blocked = 0x08894BD8u, .choose = 0x08897124u, .refresh = 0x0889573Cu,
            .show = 0x08898B50u, .drop = 0x08897944u, .send = 0x08897CE0u,
            .ability = 0x088D25E4u, .sound = 0x08811C7Cu, .refused = 0x156u,
            .call_procedure = 0x08841F1Cu, .bank = 0x08A24D98u, .bank_is_pointer = 0,
            .returned = 0x120u, .title_procedure = 232u,
            .logo_update = 0x2F050u, .logo_first = 0x2EF70u, .logo_done = 0x2EDD4u,
        };
    } else {
        return;
    }
    region = r;
    address_ready = 1;
    sceKernelPrintf("PortableOpsPPSSPP: %s region\n", region_name(r));
}

/* ---------------------------------------------------------------------- */
/* Right-stick camera and analog stalking                                 */
/* ---------------------------------------------------------------------- */

static int (*getCamera)(int *input);
static int (*getInputPo)(char *input);
static u32 stalk_added_to;
static u32 stalk_game_held;
static int camera_found;
static int input_found;

static int getCameraPatched(int *input) {
    int k1 = pspSdkSetK1(0);

    SceCtrlData pad;
    sceCtrlPeekBufferPositive(&pad, 1);

    input[752 / 4] = pad.Rsrv[0] - 128;
    input[756 / 4] = pad.Rsrv[1] - 128;

    pspSdkSetK1(k1);
    return getCamera(input);
}

static int getInputPoPatched(char *input) {
    const u32 player = (u32)input;

    /* Put the held-button word back before the game recomputes pressed and
       released from it, so a real Triangle press still registers. */
    if (stalk_added_to == player) {
        stalk_added_to = 0;
        if (game_lw(player + 0x724u) == (stalk_game_held | 0x1000u))
            game_sw(player + 0x724u, stalk_game_held);
    }

    int res = getInputPo(input);
    int k1 = pspSdkSetK1(0);

    SceCtrlData pad;
    sceCtrlPeekBufferPositive(&pad, 1);

    if (options.right_stick_camera) {
        if (pad.Rsrv[0] < 64 || pad.Rsrv[0] > 192) input[1842] = pad.Rsrv[0] - 128;
        if (pad.Rsrv[1] < 64 || pad.Rsrv[1] > 192) input[1843] = pad.Rsrv[1] - 128;
    }

    /* Analog stalking: a small movement-stick tilt stalks without pressing
       Triangle. The game's movement strength is 0 or at least 128; stalk
       below half travel (128 + 0.50 * 127 = 191). */
    if (options.analog_stalking) {
        const u32 held = game_lw(player + 0x724u);
        const u32 strength = game_lhu(player + 0x730u);
        if (strength != 0 && strength < 191u && (held & 0x1000u) == 0) {
            stalk_game_held = held;
            stalk_added_to = player;
            game_sw(player + 0x724u, held | 0x1000u);
        }
    }

    pspSdkSetK1(k1);
    return res;
}

static void installControls(u32 text_addr, u32 text_size) {
    for (u32 i = 0; i + 0x40u <= text_size; i += 4u) {
        const u32 addr = text_addr + i;

        const u32 camera_head = _lw(addr + 0x00);
        if (options.right_stick_camera && (camera_head == 0x5040004F || camera_head == 0x50400052) &&
            _lw(addr + 0x04) == 0x02402021 && _lw(addr + 0x08) == 0xAE0002F0) {
            _sw(0, addr + 0x00);
            _sw(0, addr + 0x08);
            _sw(0, addr + 0x0C);
            if (camera_head == 0x5040004F) {
                HIJACK_FUNCTION(addr - 0x3C, getCameraPatched, getCamera);
            } else {
                HIJACK_FUNCTION(addr - 0x48, getCameraPatched, getCamera);
            }
            camera_found = 1;
            continue;
        }

        if ((options.right_stick_camera || options.analog_stalking) && _lw(addr + 0x00) == 0x27BDFFC0 &&
            _lw(addr + 0x0C) == 0x2407FFFF && _lw(addr + 0x38) == 0xE7B40030) {
            HIJACK_FUNCTION(addr + 0x00, getInputPoPatched, getInputPo);
            input_found = 1;
            continue;
        }
    }

    sceKernelDcacheWritebackAll();
    sceKernelIcacheClearAll();
    sceKernelPrintf("PortableOpsPPSSPP: controls camera=%d input=%d\n", camera_found, input_found);
}

/* ---------------------------------------------------------------------- */
/* Quick equip                                                            */
/* ---------------------------------------------------------------------- */

static u32 last_dpad;
static u32 last_buttons;
static u32 swallowed;
static u32 pad_update_copy[0x30 / 4];

typedef u32 (*Fn1)(u32);
typedef u32 (*Fn2)(u32, u32);
typedef u32 (*Fn3)(u32, u32, u32);
typedef void (*PadUpdateFn)(u32);

static PadUpdateFn pad_update_original;
static Fn1 game_blocked;
static Fn3 game_choose;
static Fn2 game_refresh;
static Fn2 game_show;
static Fn1 game_drop;
static Fn1 game_send;
static Fn2 game_ability;
static Fn1 game_sound;

static void choose_slot(u32 wheel, u32 slot) {
    const u32 again = game_lw(wheel + 0x4Cu) == slot;
    game_sw(wheel + 0x48u, slot);
    const u32 done = game_choose(wheel, slot, again ? 0u : 1u);
    if ((s32)done <= 0) return;
    if (again == 0u) game_sw(wheel + 0x4Cu, slot);
    game_refresh(wheel, K_NONE);
    game_show(wheel, slot);
    if (again != 0u) game_sw(wheel + 0x4Cu, K_NONE);
}

static void give_up(u32 wheel, u32 slot, Fn1 action) {
    game_sw(wheel + 0x4Cu, slot);
    const u32 done = action(wheel);
    if (done == 0u) return;
    game_refresh(wheel, K_NONE);
    game_show(wheel, slot);
}

static void after_pad(void) {
    const u32 wheel = game_lw(at.wheel);
    const u32 settings = game_lw(at.settings);
    const u32 held = game_lw(at.pad);
    if (!game_range(wheel, 0xB0u) || !game_range(settings, 0xB0u)) {
        last_dpad = last_buttons = swallowed = 0u;
        return;
    }

    u32 masks[4] = {K_SLOT_MASKS};
    u32 dpad = 0u;
    for (int i = 0; i < 4; ++i) dpad |= masks[i] = game_lw(settings + masks[i]);
    const u32 drop = game_lw(settings + K_DROP_MASK);
    const u32 send = game_lw(settings + K_SEND_MASK);
    const u32 now = held & dpad;
    const u32 pressed = now & ~last_dpad;
    const u32 buttons = held & (drop | send);
    const u32 button_pressed = buttons & ~last_buttons;
    last_dpad = now;
    last_buttons = buttons;

    if (game_lw(wheel + 0x54u) != 0u) {
        swallowed = 0u;
        return;
    }
    if (game_blocked(wheel) != 0u) {
        swallowed = 0u;
        return;
    }

    u32 held_slot = 0u;
    u32 pressed_slot = 0u;
    while (held_slot < 4u && (now & masks[held_slot]) == 0u) ++held_slot;
    while (pressed_slot < 4u && (pressed & masks[pressed_slot]) == 0u) ++pressed_slot;

    if (held_slot < 4u) swallowed |= button_pressed;
    swallowed &= buttons;

    for (int i = 0; i < 3; ++i) {
        static const u32 words[3] = {0x0u, 0x14u, 0x18u};
        const u32 address = at.pad + words[i];
        game_sw(address, game_lw(address) & ~(dpad | swallowed));
    }

    if (held_slot < 4u && (button_pressed & drop) != 0u) {
        give_up(wheel, held_slot, game_drop);
    } else if (held_slot < 4u && (button_pressed & send) != 0u) {
        const u32 player = game_lw(at.player);
        if (game_range(player, 4u) && game_ability(player, K_DELIVERY) != 0u)
            give_up(wheel, held_slot, game_send);
        else
            game_sound(at.refused);
    } else if (pressed_slot < 4u) {
        choose_slot(wheel, pressed_slot);
    }
}

static void pad_update_patched(u32 arg) {
    pad_update_original(arg);
    after_pad();
}

static int installPadUpdate(void) {
    if (pad_update_installed) return 1;
    if (!address_ready || !game_range(at.pad_update, 8u) || _lw(at.pad_update) == 0u) return 0;

    /* The function's second instruction is a branch, so the usual two-
       instruction trampoline would put a branch in a jump delay slot.
       Copy the whole small function instead and call the copy. */
    for (int i = 0; i < 0x30 / 4; ++i)
        pad_update_copy[i] = _lw(at.pad_update + (u32)i * 4u);
    pad_update_original = (PadUpdateFn)pad_update_copy;

    game_blocked = (Fn1)at.blocked;
    game_choose = (Fn3)at.choose;
    game_refresh = (Fn2)at.refresh;
    game_show = (Fn2)at.show;
    game_drop = (Fn1)at.drop;
    game_send = (Fn1)at.send;
    game_ability = (Fn2)at.ability;
    game_sound = (Fn1)at.sound;

    MAKE_JUMP(at.pad_update, pad_update_patched);
    _sw(0, at.pad_update + 4u);
    sceKernelDcacheWritebackAll();
    sceKernelIcacheClearAll();
    pad_update_installed = 1;
    sceKernelPrintf("PortableOpsPPSSPP: patched pad update at %08x\n", (unsigned int)at.pad_update);
    return 1;
}

/* ---------------------------------------------------------------------- */
/* Startup skip                                                           */
/* ---------------------------------------------------------------------- */

typedef void (*CallProcedureFn)(u32, u32, u32, u32);
typedef u32 (*LogoUpdateFn)(u32);
static CallProcedureFn call_procedure_original;
static LogoUpdateFn logo_update_original;
static u32 logo_base;
static volatile int movie_skipped;
static volatile int logos_skipped;

static void callProcedurePatched(u32 a0, u32 a1, u32 a2, u32 a3) {
    if (a0 == at.title_procedure) {
        u32 bank = at.bank;
        if (at.bank_is_pointer) bank = game_lw(bank);
        if (game_range(bank + at.returned, 4u)) {
            const u32 word = bank + at.returned;
            if (game_lw(word) == 0u) {
                game_sw(word, 1u);
                if (!movie_skipped) {
                    movie_skipped = 1;
                    sceKernelPrintf("PortableOpsPPSSPP: skipping opening movie\n");
                }
            }
        }
    }
    call_procedure_original(a0, a1, a2, a3);
}

static u32 logoUpdatePatched(u32 actor) {
    if (game_range(actor + 0x58u, 4u) && game_lw(actor + 0x58u) == logo_base + at.logo_first) {
        game_sw(actor + 0x58u, logo_base + at.logo_done);
        if (!logos_skipped) {
            logos_skipped = 1;
            sceKernelPrintf("PortableOpsPPSSPP: skipping logo screens\n");
        }
    }
    return logo_update_original(actor);
}

static int installCallProcedure(void) {
    if (call_procedure_installed) return 1;
    if (!address_ready || !game_range(at.call_procedure, 8u) || _lw(at.call_procedure) == 0u) return 0;
    call_procedure_original = (CallProcedureFn)0u;
    HIJACK_FUNCTION(at.call_procedure, callProcedurePatched, call_procedure_original);
    sceKernelDcacheWritebackAll();
    sceKernelIcacheClearAll();
    call_procedure_installed = 1;
    sceKernelPrintf("PortableOpsPPSSPP: patched call_procedure at %08x\n", (unsigned int)at.call_procedure);
    return 1;
}

static int installLogo(u32 address) {
    logo_base = address - at.logo_update;
    logo_update_original = (LogoUpdateFn)0u;
    HIJACK_FUNCTION(address, logoUpdatePatched, logo_update_original);
    sceKernelDcacheWritebackAll();
    sceKernelIcacheClearAll();
    sceKernelPrintf("PortableOpsPPSSPP: hooked logo update at %08x (base %08x)\n", (unsigned int)address,
                    (unsigned int)logo_base);
    return 1;
}

static int scanStage(u32 text_address, u32 text_size) {
    static const u32 shape[4] = {K_LOGO_UPDATE_SHAPE};
    for (u32 i = 0; i + 0x10u <= text_size; i += 4u) {
        const u32 address = text_address + i;
        if (_lw(address) == shape[0] && _lw(address + 4u) == shape[1] && _lw(address + 8u) == shape[2] &&
            _lw(address + 12u) == shape[3])
            return installLogo(address);
    }
    return 0;
}

/* ---------------------------------------------------------------------- */
/* Module watcher                                                         */
/* ---------------------------------------------------------------------- */

static void checkModules(void) {
    if (region == REGION_UNKNOWN) {
        const Region found = detect_region();
        if (found != REGION_UNKNOWN) configure_region(found);
    }

    SceUID modules[64];
    int count = 0;
    if (sceKernelGetModuleIdList(modules, sizeof(modules), &count) < 0) return;

    int stage_present = 0;
    for (int i = 0; i < count; ++i) {
        SceKernelModuleInfo info;
        info.size = sizeof(info);
        if (sceKernelQueryModuleInfo(modules[i], &info) < 0) continue;

        if (strcmp(info.name, "mgp_main") == 0) {
            if (!controls_installed) {
                if (options.right_stick_camera || options.analog_stalking)
                    installControls(info.text_addr, info.text_size);
                controls_installed = 1;
            }
            if (address_ready) {
                if (options.skip_opening_movie) installCallProcedure();
                if (options.quick_equip) installPadUpdate();
            }
        }

        if (address_ready && options.skip_logos && strcmp(info.name, "mgp_stage") == 0) {
            stage_present = 1;
            if (modules[i] != scanned_stage_id || info.text_addr != scanned_stage_base) {
                scanned_stage_id = modules[i];
                scanned_stage_base = info.text_addr;
                scanStage(info.text_addr, info.text_size);
            }
        }
    }
    if (!stage_present) {
        scanned_stage_id = 0u;
        scanned_stage_base = 0u;
    }
}

static int watchThread(SceSize args, void *argp) {
    (void)args;
    (void)argp;
    for (;;) {
        checkModules();
        sceKernelDelayThread(250000);
    }
    return 0;
}

int module_start(SceSize args, void *argp) {
    (void)args;
    (void)argp;
    sceCtrlSetSamplingMode(PSP_CTRL_MODE_ANALOG);
    load_options();
    checkModules();
    SceUID thread = sceKernelCreateThread("po_ppsspp_watch", watchThread, 0x20, 0x4000, 0, NULL);
    if (thread >= 0) sceKernelStartThread(thread, 0, NULL);
    return 0;
}
