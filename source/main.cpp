#include "included/global.hpp"
#include "included/mixer.hpp"

#include "included/image2.hpp"
#include "included/audio.hpp"
#include "included/state.hpp"
#include "included/save.hpp"
#include "included/power.hpp"
#include "included/time.hpp"
#include "included/camera.hpp"

#include "included/warning.hpp"
#include "included/menu.hpp"
#include "included/newspaper.hpp"
#include "included/nightinfo.hpp"
#include "included/nightload.hpp"
#include "included/office.hpp"
#include "included/customnight.hpp"
#include "included/sixam.hpp"
#include "included/dead.hpp"
#include "included/ending.hpp"
#include "included/jumpscare.hpp"
#include "included/image.h"
#include "included/graphics.h"
#include "included/perspective.hpp"
#include "included/transition.hpp"
#include "included/options.hpp"

#include <cstdlib>
#include <cstddef>
#include <cstdio>
#include <cstring>
#include <psprtc.h>

using namespace std;

constexpr int BUF_WIDTH = 512;
constexpr int SCR_WIDTH = 480;
constexpr int SCR_HEIGHT = 272;

PSP_MODULE_INFO("FNaF 1 PSP v1.1", 0, 1, 0);
PSP_MAIN_THREAD_ATTR(THREAD_ATTR_USER | THREAD_ATTR_VFPU);
PSP_HEAP_SIZE_KB(-1024);

unsigned int __attribute__((aligned(16))) DisplayList[16384];

u64 g_frameTick = 0;

static size_t guMemoryUsed = 0;
static const size_t GU_MEMORY_LIMIT = 32 * 1024;
static bool guFrameOpen = false;
static bool guHasDraws = false;

// ---- debug ----
static bool guDebugOn = false;
static int dbgSelectPrev = 0;
static Image* dbgFont = nullptr;

static const char dbgChars[] = "0123456789%KVFRM ";
static const unsigned char dbgGlyphs[17][5] = {
	{0b111,0b101,0b101,0b101,0b111}, // 0
	{0b010,0b110,0b010,0b010,0b111}, // 1
	{0b111,0b001,0b111,0b100,0b111}, // 2
	{0b111,0b001,0b111,0b001,0b111}, // 3
	{0b101,0b101,0b111,0b001,0b001}, // 4
	{0b111,0b100,0b111,0b001,0b111}, // 5
	{0b111,0b100,0b111,0b101,0b111}, // 6
	{0b111,0b001,0b010,0b010,0b010}, // 7
	{0b111,0b101,0b111,0b101,0b111}, // 8
	{0b111,0b101,0b111,0b001,0b111}, // 9
	{0b101,0b001,0b010,0b100,0b101}, // %
	{0b101,0b101,0b110,0b101,0b101}, // K
	{0b101,0b101,0b101,0b101,0b010}, // V
	{0b111,0b100,0b111,0b100,0b100}, // F
	{0b110,0b101,0b110,0b101,0b101}, // R
	{0b101,0b111,0b111,0b101,0b101}, // M
	{0b000,0b000,0b000,0b000,0b000}  // space
};

static void initDebugFont(){
	if (dbgFont) return;
	dbgFont = newImage(17 * 4, 8);
	if (!dbgFont) return;
	for (int c = 0; c < 17; c++)
		for (int y = 0; y < 5; y++)
			for (int x = 0; x < 3; x++)
				if (dbgGlyphs[c][y] & (1 << (2 - x)))
					dbgFont->data[(1 + y) * dbgFont->textureWidth + c * 4 + x] = 0xFFFFFFFF;
}

static void drawDebugText(int x, int y, const char* s){
	if (!dbgFont) return;
	int cx = x;
	for (const char* p = s; *p; p++){
		const char* f = strchr(dbgChars, *p);
		if (f){
			drawSpriteAlphaScaled((int)(f - dbgChars) * 4, 1, 3, 5, dbgFont, cx, y, 255, 2.0f);
		}
		cx += 8;
	}
}

extern "C" void* guGetMemoryChecked(size_t size)
{
    if (size == 0)
        return NULL;

    size_t alignedSize = (size + 3) & ~(size_t)3;

    size_t cost = alignedSize + 8;

    if (guMemoryUsed > GU_MEMORY_LIMIT ||
        cost > GU_MEMORY_LIMIT - guMemoryUsed)
        return NULL;

    void* ptr = sceGuGetMemory((int)size);

    if (ptr) {
        guMemoryUsed += cost;
        guHasDraws = true;
    }

    return ptr;
}

extern "C" void guFinishPendingDraws(void)
{
    if (!guFrameOpen || !guHasDraws) return;

    sceGuFinish();
    sceGuSync(0, 0);

    guMemoryUsed = 0;
    guHasDraws = false;
    sceGuStart(GU_DIRECT, DisplayList);
    perspective::rebind();
}

int exit_callback(int, int, void*) {
    sceKernelExitGame();
    return 0;
}

int callbackThread(SceSize, void*){
    int cbid = sceKernelCreateCallback("Exit Callback", exit_callback, NULL);
    sceKernelRegisterExitCallback(cbid);

    sceKernelSleepThreadCB();
    return 0;
}

void setupCallbacks(){
    int thid = sceKernelCreateThread("update_thread", callbackThread, 0x11, 0xFA0, 0, NULL);
    if (thid >= 0){
        sceKernelStartThread(thid, 0, NULL);
    }
}

void* fbp0 = NULL;
void* fbp1 = NULL;
static void* drawTarget = NULL;


void* shownBuffer(){
    return drawTarget == fbp0 ? fbp1 : fbp0;
}

void InitGU()
{
    // -----------------------------------------
    // Framebuffer initialization
    // -----------------------------------------
    fbp0 = getStaticVramBuffer(BUF_WIDTH, SCR_HEIGHT, GU_PSM_5650);
    fbp1 = getStaticVramBuffer(BUF_WIDTH, SCR_HEIGHT, GU_PSM_5650);

    // -----------------------------------------
    // GU initialization
    // -----------------------------------------
    sceGuInit();

    guMemoryUsed = 0;
    sceGuStart(GU_DIRECT, DisplayList);

    // -----------------------------------------
    // Display configuration
    // -----------------------------------------
    sceGuDrawBuffer(GU_PSM_5650, fbp0, BUF_WIDTH);
    drawTarget = fbp0;
    sceGuDispBuffer(SCR_WIDTH, SCR_HEIGHT, fbp1, BUF_WIDTH);

    sceGuOffset(2048 - (SCR_WIDTH / 2), 2048 - (SCR_HEIGHT / 2));

    sceGuViewport(2048, 2048, SCR_WIDTH, SCR_HEIGHT);

    sceGuScissor(0, 0, SCR_WIDTH, SCR_HEIGHT);
    sceGuEnable(GU_SCISSOR_TEST);

    sceGuClear(GU_COLOR_BUFFER_BIT);

    // -----------------------------------------
    // Rendering configuration
    // -----------------------------------------
    sceGuFrontFace(GU_CW);
    sceGuShadeModel(GU_FLAT);

    sceGuEnable(GU_CULL_FACE);

    // -----------------------------------------
    // Alpha and blending
    // -----------------------------------------
    sceGuAlphaFunc(GU_GREATER, 0, 0xff);
    sceGuEnable(GU_ALPHA_TEST);

    sceGuEnable(GU_BLEND);
    sceGuBlendFunc(GU_ADD, GU_SRC_ALPHA, GU_ONE_MINUS_SRC_ALPHA, 0, 0);

    // -----------------------------------------
    // Texture configuration
    // -----------------------------------------
    sceGuTexMode(GU_PSM_5650, 0, 0, 0);
    sceGuTexFunc(GU_TFX_REPLACE, GU_TCC_RGBA);
    sceGuTexFilter(GU_NEAREST, GU_NEAREST);

    sceGuEnable(GU_TEXTURE_2D);

    // -----------------------------------------
    // Finish initialization
    // -----------------------------------------
    sceGuFinish();
    sceGuSync(0, 0);

    sceDisplayWaitVblankStart();
    sceGuDisplay(GU_TRUE);
}

static void renderCurvedCamera(){
	if (!camera::isUsing || camera::closing) return;

	const bool curved = camera::whichCamera != 9 && !camera::interference::feedHidden();

	if (curved) perspective::begin();
	camera::render::renderCamera();
	if (curved) perspective::end(drawTarget);
}

void initEngine(){
    setupCallbacks();
    pspDebugScreenInit();

	srand(sceKernelGetSystemTimeLow());

    sceCtrlSetSamplingCycle(0);
    sceCtrlSetSamplingMode(PSP_CTRL_MODE_ANALOG);

    InitGU();

    resetVRam();

    VirtualFileInit();
	mixerInitAuto();
}

extern "C" void imageInit(int useCamPool);
namespace sprite { namespace UI { namespace office { void reserveCamPaths(); }}}

void initGame(){
    save::file();
    options::load();

    imageInit(mixerIsLowMem() ? 1 : 0);
    sprite::UI::office::reserveCamPaths();
    image::global::n_static::loadStatic();
    image::global::n_static2::loadStatic2();
    image::warning::loadWarning();
	sfx::menu::loadMenuSfx();
}

bool reseted = true;

void resetMain(){
    if (reseted == false){
        sprite::UI::office::freddyPosition = 0;
        sprite::UI::office::bonniePosition = 0;
        sprite::UI::office::chicaPosition = 0;
        sprite::UI::office::foxyPosition = 0;

		warning::reset();
        timegame::reset();
        office::reset();
        camera::reset();
        power::reset();
        animatronic::reset();
        nightinfo::reset();
		nightload::reset();
        sixam::reset();
        jumpscare::reset();
        newspaper::reset();
        dead::reset();
        customnight::reset();
        ending::reset();

        reseted = true;
    }
}

void handleWarningState(const SceCtrlData& ctrlData){
    warning::render::renderWarning();
    warning::next::initMenu(ctrlData.Buttons & PSP_CTRL_CROSS);
}

void handleRareState(){
    menu::rare::render();
    menu::rare::update();

    resetMain();
}

static u64 wipeHoldStart = 0;
static bool wipeDone = false;
static const u64 WIPE_HOLD_MICROS = 2000000ULL;

static void updateSaveWipe(const SceCtrlData& ctrlData){
    if (!(ctrlData.Buttons & PSP_CTRL_TRIANGLE)){
        wipeHoldStart = 0;
        wipeDone = false;
        return;
    }
    if (wipeDone) return;

    u64 now = g_frameTick;
    if (wipeHoldStart == 0){ wipeHoldStart = now; return; }

    if (now - wipeHoldStart >= WIPE_HOLD_MICROS){
        save::clearData();
        save::whichNight = 1;
        save::mode1Unlocked = 0;
        save::mode2Unlocked = 0;
        save::starAmount = 0;

        menu::menuCursor::cursorPos = 0;
        menu::menuCursor::moveCursor();

        sfx::menu::playMenuMove();
        wipeDone = true;
    }
}

float cursorMoveTime = 5;
static constexpr int NEW_GAME_DELAY = 20;
static bool optionHeld = false;

static void handleOptionsMenu(const SceCtrlData& ctrlData){
    static const int optionW[options::COUNT] = {359, 122, 396};
    static const int optionY[options::COUNT] = {58, 118, 178};
    static const float optionScale[options::COUNT] = {0.5f, 0.41f, 0.41f};

    for (int i = 0; i < options::COUNT; i++){
        const int x = (SCR_WIDTH - (int)(optionW[i] * optionScale[i])) / 2;
        drawSpriteAlphaScaled(0, 0, optionW[i], 34, image::menu::optionText[i], x, optionY[i], 0, optionScale[i]);

        if (options::isOn(i)){
            drawSpriteAlphaScaled(0, 0, 50, 34, image::menu::cheatOn, (SCR_WIDTH - 20) / 2, optionY[i] + 24, 0, 0.4f);
        } else {
            drawSpriteAlphaScaled(0, 0, 75, 34, image::menu::cheatOff, (SCR_WIDTH - 30) / 2, optionY[i] + 24, 0, 0.4f);
        }

        if (i == options::selected){
            drawSpriteAlphaScaled(0, 0, 43, 26, image::menu::selectionCursor, x - 29, optionY[i] + 3, 0, 0.43f);
        }
    }

    drawSpriteAlphaScaled(0, 0, 115, 34, sprite::UI::customnight::exit, 395, 242, 0, 0.5f);

    const bool crossDown = ctrlData.Buttons & PSP_CTRL_CROSS;
    const bool crossPressed = crossDown && !optionHeld;
    optionHeld = crossDown;

    if (crossPressed){
        options::toggle(options::selected);
        sfx::menu::playMenuMove();
        return;
    }

    if (cursorMoveTime > 0){
        cursorMoveTime -= 1;
        return;
    }

    switch (ctrlData.Buttons){
        case PSP_CTRL_UP:
        case PSP_CTRL_DOWN:
            options::selected = (options::selected + (ctrlData.Buttons == PSP_CTRL_UP ? options::COUNT - 1 : 1)) % options::COUNT;
            sfx::menu::playMenuMove();
            cursorMoveTime = 7;
            break;
        case PSP_CTRL_CIRCLE:
            perspective::unload();
            menu::menuCursor::optionsMode = false;
            menu::menuCursor::onOptions = true;
            cursorMoveTime = 7;
            break;
    }
}

void handleMenuState(SceCtrlData ctrlData){
	if (menu::menuCursor::newGameFrames == 0) updateSaveWipe(ctrlData);

    const bool curved = menu::menuCursor::optionsMode;

    if (curved) perspective::begin();
    menu::render::renderBackground();
    menu::render::animateBackground();
	menu::render::animateBackgroundAlpha();

    menu::n_static::renderStatic();
    menu::n_static::animateStatic();
	menu::n_static2::render();
	menu::n_static2::animate();
    if (curved) perspective::end(drawTarget);

    if (menu::menuCursor::optionsMode){
        handleOptionsMenu(ctrlData);
        resetMain();
        return;
    }

    if (menu::menuCursor::unlocksMode){
        static int unlockRow = 0;

        static const int cheatX[3] = {50, 150, 238};
        static const int cheatW[3] = {201, 120, 102};
        static const int cheatH[3] = {70, 70, 72};
        const float cheatScale = 0.36f;

        for (int i = 0; i < 3; i++){
            drawSpriteAlphaScaled(0, 0, cheatW[i], cheatH[i], image::menu::selectionText2[i], cheatX[i], 136, 0, cheatScale);

            const int cx = cheatX[i] + (int)(cheatW[i] * cheatScale) / 2;
            if (menu::cheats::isOn(i)){
                drawSpriteAlphaScaled(0, 0, 53, 34, image::menu::cheatOn,  cx - 13, 165, 0, 0.4f);
            } else {
                drawSpriteAlphaScaled(0, 0, 79, 34, image::menu::cheatOff, cx - 16, 165, 0, 0.4f);
            }
        }

        static const int plushX[4] = {25, 136, 247, 358};
        const int plushY = 20;
        for (int i = 0; i < 4; i++){
            drawSpriteAlphaScaled(0, i * 80, 192, 80, image::menu::plushIcons, plushX[i], plushY, 0, 0.5f);
            if (menu::plush::chosen[i]){
                drawSpriteAlphaScaled(0, 0, 50, 50, image::menu::plushSelected, plushX[i] + 78, plushY+23, 0, 0.25f);
            }
        }
        if (unlockRow == 1){
            drawSpriteAlphaScaled(0, 0, 190, 80, image::menu::plushCursor, plushX[menu::plush::selected], plushY, 0, 0.5f);
        }

		drawSpriteAlphaScaled(0, 0, 115, 34, sprite::UI::customnight::exit, 395, 242, 0, 0.5f);

        if (unlockRow == 0){
            const int selCX = cheatX[menu::cheats::selected] + (int)(cheatW[menu::cheats::selected] * cheatScale) / 2;
            drawSpriteAlphaScaled(0, 0, 26, 43, image::menu::selectionCursor2, selCX - 5, 190, 0, 0.4f);
        }

        if (cursorMoveTime <= 0){
            switch (ctrlData.Buttons){
                case PSP_CTRL_UP:
                    unlockRow = (unlockRow + 1) % 2;
                    sfx::menu::playMenuMove();
                    cursorMoveTime = 7;
                    break;
                case PSP_CTRL_DOWN:
                    unlockRow = (unlockRow + 1) % 2;
                    sfx::menu::playMenuMove();
                    cursorMoveTime = 7;
                    break;
                case PSP_CTRL_LEFT:
                    if (unlockRow == 0){
                        menu::cheats::selected = (menu::cheats::selected + 2) % 3;
                    } else {
                        menu::plush::selected = (menu::plush::selected + 3) % 4;
                    }
                    sfx::menu::playMenuMove();
                    cursorMoveTime = 7;
                    break;
                case PSP_CTRL_RIGHT:
                    if (unlockRow == 0){
                        menu::cheats::selected = (menu::cheats::selected + 1) % 3;
                    } else {
                        menu::plush::selected = (menu::plush::selected + 1) % 4;
                    }
                    sfx::menu::playMenuMove();
                    cursorMoveTime = 7;
                    break;
                case PSP_CTRL_CROSS:
                    if (unlockRow == 0){
                        menu::cheats::toggle(menu::cheats::selected);
                    } else {
                        menu::plush::chosen[menu::plush::selected] = !menu::plush::chosen[menu::plush::selected];
                    }
                    sfx::menu::playMenuMove();
                    cursorMoveTime = 7;
                    break;
                case PSP_CTRL_CIRCLE:
                    menu::menuCursor::unlocksMode = false;
                    menu::menuCursor::onUnlocks = true;
                    unlockRow = 0;
                    cursorMoveTime = 7;
                    break;
            }
        }
        else{
            cursorMoveTime -= 1;
        }
        resetMain();
        return;
    }

    if (menu::menuCursor::warningMode){
        menu::render::renderLogo();

        drawSpriteAlphaScaled(0, 0, 357, 36, image::menu::warning, 64, 153, 0, 0.3f);
        drawSpriteAlphaScaled(0, 0, 48, 34, image::menu::warnNo,  64, 178, 0, 0.38f);
        drawSpriteAlphaScaled(0, 0, 76, 34, image::menu::warnYes, 64, 208, 0, 0.38f);

        const int warnY = (menu::menuCursor::warnSel == 0) ? 208 : 178;
        drawSpriteAlphaScaled(0, 0, 43, 26, image::menu::selectionCursor, 34, warnY, 0, 0.43f);

        if (cursorMoveTime <= 0){
            switch (ctrlData.Buttons){
                case PSP_CTRL_UP:
                case PSP_CTRL_DOWN:
                    menu::menuCursor::warnSel = (menu::menuCursor::warnSel + 1) % 2;
                    sfx::menu::playMenuMove();
                    cursorMoveTime = 7;
                    break;
                case PSP_CTRL_CROSS:
                    if (menu::menuCursor::warnSel == 0){
                        menu::menuCursor::startNewGame();
                    } else {
                        menu::menuCursor::warningMode = false;
                    }
                    cursorMoveTime = 7;
                    break;
                case PSP_CTRL_CIRCLE:
                    menu::menuCursor::warningMode = false;
                    cursorMoveTime = 7;
                    break;
            }
        }
        else{
            cursorMoveTime -= 1;
        }
        resetMain();
        return;
    }

    menu::render::renderLogo();
    menu::render::renderCopyright();
    menu::render::renderTip();
    menu::render::renderStars();
    menu::menuCursor::renderCursor();

    if (menu::menuCursor::newGameFrames > 0){
        if (++menu::menuCursor::newGameFrames > NEW_GAME_DELAY){
            menu::menuCursor::newGameFrames = 0;
            newspaper::start();
            menu::menuCursor::initNewspaper();
        }
        resetMain();
        return;
    }

    if (cursorMoveTime <= 0){
        switch (ctrlData.Buttons){
            case PSP_CTRL_CROSS:
                if (menu::menuCursor::onOptions){
                    menu::menuCursor::initOptions();
                    optionHeld = true;
                } else if (menu::menuCursor::onUnlocks){
                    menu::menuCursor::initUnlocks();
                } else {
                    menu::menuCursor::select();
                }
                cursorMoveTime = 7;
                break;
            case PSP_CTRL_RIGHT:
                if (menu::menuCursor::onOptions) break;
                menu::menuCursor::onUnlocks = true;
                sfx::menu::playMenuMove();
                cursorMoveTime = 7;
                break;
            case PSP_CTRL_LEFT:
                if (menu::menuCursor::onUnlocks || menu::menuCursor::onOptions){
                    menu::menuCursor::onUnlocks = false;
                    menu::menuCursor::onOptions = false;
                    sfx::menu::playMenuMove();
                    cursorMoveTime = 7;
                }
                break;
            case PSP_CTRL_UP: {
				if (menu::menuCursor::onOptions) break;
				if (menu::menuCursor::onUnlocks){
					menu::menuCursor::onUnlocks = false;
					menu::menuCursor::onOptions = true;
					sfx::menu::playMenuMove();
					cursorMoveTime = 7;
					break;
				}
				int oldPos = menu::menuCursor::cursorPos;
				menu::menuCursor::cursorPos -= 1;
				menu::menuCursor::moveCursor();
				if (menu::menuCursor::cursorPos != oldPos){
					sfx::menu::playMenuMove();
				}
				cursorMoveTime = 7;
				break;
			}
			case PSP_CTRL_DOWN: {
				if (menu::menuCursor::onUnlocks) break;
				if (menu::menuCursor::onOptions){
					menu::menuCursor::onOptions = false;
					menu::menuCursor::onUnlocks = true;
					sfx::menu::playMenuMove();
					cursorMoveTime = 7;
					break;
				}
				int oldPos = menu::menuCursor::cursorPos;
				menu::menuCursor::cursorPos += 1;
				menu::menuCursor::moveCursor();
				if (menu::menuCursor::cursorPos != oldPos){
					sfx::menu::playMenuMove();
				}
				cursorMoveTime = 7;
				break;
			}
        }
    }
    else{
        cursorMoveTime -= 1;
    }

    resetMain();
}

void handleNewspaperState(const SceCtrlData& ctrlData){
    newspaper::render::renderNewspaper();
    newspaper::next::initNightinfo(ctrlData.Buttons & PSP_CTRL_CROSS);

    resetMain();
}

void handleNightInfoState(){
    nightinfo::render::renderNightinfo();
	nightinfo::n_static2::animate();

    nightinfo::next::loadNightload();
	nightinfo::next::initNightload();

    resetMain();
}

void handleNightloadState(){
    nightload::render::renderClock();

    if (!nightload::firstFrameShown) {
        nightload::firstFrameShown = true;
    } else if (!nightload::loaded) {
        nightload::next::loadOffice();
        nightload::loaded = sprite::UI::office::camsPreloaded() && (!sprite::UI::office::foxyRunWanted || sprite::UI::office::foxyRunLoaded);
    } else {
        nightload::next::initOffice();
    }

    resetMain();
}

static int lastCircusRoll = -1;
static u64 lastCircusCheckTick = 0;
static u64 circusTickResolution = 0;

static u64 knockLast = 0;
static void knockTick() {
    u64 now = g_frameTick;

    if (knockLast == 0) {
        knockLast = now;
        return;
    }

    if (now - knockLast < 10000000ULL) return;

    knockLast = now;

    if (rand() % 50 == 0) {
        sfx::office::playKnock();
    }
}

static bool pauseActive = false;
static int pauseDebounce = 0;
static bool honkHeld = false;
static bool camTriggerHeld = false;

static office::Direction lookDirection(const SceCtrlData& ctrlData){
	if (options::isOn(options::CONSOLE_CONTROLS)){
		constexpr int CENTER = 128;
		constexpr int DEAD_ZONE = 48;
		if (ctrlData.Lx < CENTER - DEAD_ZONE) return office::Direction::Right;
		if (ctrlData.Lx > CENTER + DEAD_ZONE) return office::Direction::Left;
		return office::Direction::None;
	}

	switch (ctrlData.Buttons){
		case PSP_CTRL_LEFT:  return office::Direction::Right;
		case PSP_CTRL_RIGHT: return office::Direction::Left;
		default:             return office::Direction::None;
	}
}

static void renderPauseMenu(SceCtrlData ctrlData){
	Image *pz = sprite::UI::office::pause;
	Image *pc = sprite::UI::office::pauseContinue;
	Image *pm = sprite::UI::office::pauseMenu;

	if (pz) drawSpriteAlpha(0, 0, 128, 34, pz, (480 - 128) / 2, 90, 0);
	if (pc) drawSpriteAlphaScaled(0, 0, 253, 34, pc, 190, 140, 0, 0.45f);
	if (pm) drawSpriteAlphaScaled(0, 0, 147, 34, pm, 210, 170, 0, 0.45f);

	if (pauseDebounce == 0){
		if (ctrlData.Buttons & PSP_CTRL_CROSS){
			honkHeld = true;
			pauseActive = false;
			sndSetMuted(false);
			pauseDebounce = 10;
		}
		else if (ctrlData.Buttons & PSP_CTRL_SQUARE){
			pauseActive = false;
			sndSetMuted(false);
			pauseDebounce = 10;

			office::blackout::cancel();
			office::unloadOfficeResources();
			save::readData();
			menu::loadMenuResources(false);
			state::isOffice = false;
			state::isMenu = true;
		}
	}
}

void handleOfficeState(SceCtrlData ctrlData) {
	if (office::clickCooldown > 0) office::clickCooldown -= 1;

	if (office::blackout::active) {
		if (pauseDebounce > 0) pauseDebounce -= 1;

		if (ctrlData.Buttons & PSP_CTRL_START){
			if (pauseDebounce == 0){
				pauseActive = !pauseActive;
				sndSetMuted(pauseActive);
				pauseDebounce = 10;
			}
		}

		if (pauseActive){
			perspective::begin();
			office::blackout::render();
			perspective::end(drawTarget);
			renderPauseMenu(ctrlData);
			reseted = false;
			return;
		}

		if (!camera::isUsing) {
			office::dir = lookDirection(ctrlData);
		}

		timegame::update::updateTime();
		if (!state::isOffice) {
			reseted = false;
			return;
		}

		office::main::moveOffice();
		perspective::begin();
		office::blackout::render();
		perspective::end(drawTarget);
		office::blackout::update();
		animatronic::runPoweroutFreddy();
		reseted = false;
		return;
	}

	if (pauseDebounce > 0) pauseDebounce -= 1;

	if (ctrlData.Buttons & PSP_CTRL_START){
		if (pauseDebounce == 0){
			pauseActive = !pauseActive;
			sndSetMuted(pauseActive);
			pauseDebounce = 10;
		}
	}

	if (pauseActive){
		if (!camera::isUsing || camera::closing){
			perspective::begin();
			office::render::renderOffice();
			office::render::renderFan();
			office::render::renderPumpkin();
			office::render::renderPlush();
			office::render::renderGoldenFreddy();
			office::buttons::setButtonFrame();
			office::render::renderButtons();
			office::render::renderDoors();
			office::render::renderHalloweenLights();
			perspective::end(drawTarget);
		}
		camera::render::renderCamFlip();
		if (camera::isUsing && sprite::UI::office::loaded && (!mixerIsLowMem() || (animatronic::foxy::position != 3 && animatronic::foxy::position != 4))){
			renderCurvedCamera();
		}
		camera::n_static::renderStatic();
		camera::n_static2::render();
		camera::render::renderUi();
		power::render::renderPowerLeft();
		timegame::render::renderTime();
		office::hallucination::render();

		if (call::muteButtonVisible){
			drawSpriteAlphaScaled(0, 0, 147, 31, sprite::UI::office::muteCall, 20, 15, 0, 0.5f);
		}

		renderPauseMenu(ctrlData);

		reseted = false;
		return;
	}

	{
		const bool bZone = animatronic::bonnie::inOffice || (int)animatronic::bonnie::position == 6;
		const bool cZone = animatronic::chika::inOffice  || (int)animatronic::chika::position == 6;
		const bool fOxy  = animatronic::foxy::position >= 2;

		int vol;
		if (animatronic::freddy::inOffice)      vol = 100;
		else if (bZone && cZone)                vol = fOxy ? 75 : 50;
		else if (bZone || cZone)                vol = fOxy ? 50 : 30;
		else                                    vol = fOxy ? 30 : 0;

		ambience::office::setEarieVolume(vol);
	}

	u64 nowTick = g_frameTick;

    if (circusTickResolution == 0) {
        circusTickResolution = sceRtcGetTickResolution();
    }

    if (lastCircusCheckTick == 0) {
        lastCircusCheckTick = nowTick;
    }

    u64 fiveSeconds = circusTickResolution * 5;

    if (nowTick - lastCircusCheckTick >= fiveSeconds) {
        lastCircusCheckTick = nowTick;
        lastCircusRoll = rand() % 30;

        if (lastCircusRoll == 0) {
            sfx::office::playCircusOrgan(5);
        }
    }

    static u64 lastCamScareTick = 0;
    if (lastCamScareTick == 0) lastCamScareTick = nowTick;
    if (nowTick - lastCamScareTick >= 50000ULL) {
        lastCamScareTick = nowTick;
        sprite::UI::office::camScareRoll = rand() % 30 + 1;
    }

	knockTick();

    if (!camera::isUsing || camera::closing) {
        perspective::begin();
        office::render::renderOffice();
		office::render::renderFan();
		office::render::renderPumpkin();
		office::render::renderPlush();
		office::render::renderGoldenFreddy();
        office::main::moveOffice();
        office::lights::lights();
        office::buttons::setButtonFrame();
        office::render::renderButtons();
        office::render::renderDoors();
        office::render::renderHalloweenLights();
        perspective::end(drawTarget);
    }
	office::render::animateFan();

    camera::render::renderCamFlip();
    if (camera::isUsing && sprite::UI::office::loaded && (!mixerIsLowMem() || (animatronic::foxy::position != 3 && animatronic::foxy::position != 4))) {
        renderCurvedCamera();
    }

    animatronic::runAiLoop();
    animatronic::forceAnimatronicAiReset();

	camera::n_static::renderStatic();
    camera::n_static::animateStatic();

	camera::n_static2::render();
	camera::n_static2::animate();

    camera::render::renderUi();
	camera::buttonBlink::update();
	camera::iconBlink::update();

	if (sprite::UI::office::monitorButton){
		drawSpriteAlpha(0, 0, 195, 16, sprite::UI::office::monitorButton, 125, 245, 0);
	}

    power::render::renderPowerLeft();
    if (state::isOffice) {
        power::update::drainConstant();
        power::update::checkDrain();
    }

	call::updateMuteButtonTimer();

	office::hallucination::update();
    office::hallucination::render();

    timegame::render::renderTime();

	if (call::muteButtonVisible) {
        drawSpriteAlphaScaled(0, 0, 147, 31, sprite::UI::office::muteCall, 20, 15, 0, 0.5f);
    }

    if (state::isOffice) timegame::update::updateTime();
    if (!state::isOffice) {
        reseted = false;
        return;
    }

    if (office::closingLeft) {
        office::doors::closeLeft();
    } else if (office::openingLeft) {
        office::doors::openLeft();
    }

    if (office::closingRight) {
        office::doors::closeRight();
    } else if (office::openingRight) {
        office::doors::openRight();
    }

    if (camera::opening) {
        camera::animation::openCams();
    } else if (camera::closing) {
        camera::animation::closeCams();
        if (!state::isOffice) {
            reseted = false;
            return;
        }
    }

	if (camera::isUsing) {
		camera::pan::update();
		camera::flicker2a::update();
		camera::recording::update();
	}
	camera::interference::update();

    if (!camera::isUsing) {
        office::dir = lookDirection(ctrlData);

        office::buttonState = (ctrlData.Buttons & PSP_CTRL_CROSS) ? office::ButtonState::Down : office::ButtonState::Up;

        if (ctrlData.Buttons & PSP_CTRL_CROSS) {
            if (office::lightButtonState == office::ButtonState::Up) {
                office::lights::click();
            }
            office::lightButtonState = office::ButtonState::Held;
        } else {
            office::lightButtonState = office::ButtonState::Up;
        }

        if (ctrlData.Buttons & PSP_CTRL_CIRCLE) {
            if (office::doorButtonState == office::ButtonState::Up) {
                office::doors::doors();
            }
            office::doorButtonState = office::ButtonState::Held;
        } else {
            office::doorButtonState = office::ButtonState::Up;
        }
    }

	const bool consoleControls = options::isOn(options::CONSOLE_CONTROLS);
	const unsigned int honkButton = consoleControls ? PSP_CTRL_SQUARE : PSP_CTRL_CROSS;
	const bool honkDown = ctrlData.Buttons & honkButton;
	bool honkPressed = honkDown && !honkHeld;
	honkHeld = honkDown;

    if (ctrlData.Buttons & PSP_CTRL_SQUARE) {
        if (!call::stopped && call::muteButtonVisible) {
            call::pressMute();
            if (consoleControls) honkPressed = false;
        }
    }

	const bool triggerDown = (ctrlData.Buttons & PSP_CTRL_LTRIGGER) && !(ctrlData.Buttons & PSP_CTRL_RTRIGGER);
	if (consoleControls && triggerDown && !camTriggerHeld) {
		camera::animation::camera();
	}
	camTriggerHeld = ctrlData.Buttons & PSP_CTRL_LTRIGGER;

    switch (ctrlData.Buttons) {
        case PSP_CTRL_TRIANGLE:
            if (!consoleControls && camera::buttonState == office::ButtonState::Up) {
                camera::animation::camera();
            }
            camera::buttonState = office::ButtonState::Held;
            break;

        case PSP_CTRL_UP:
            if (camera::buttonState == office::ButtonState::Up) {
                camera::system::up();
            }
            camera::buttonState = office::ButtonState::Held;
            break;

        case PSP_CTRL_DOWN:
            if (camera::buttonState == office::ButtonState::Up) {
                camera::system::down();
            }
            camera::buttonState = office::ButtonState::Held;
            break;

        case PSP_CTRL_LEFT:
            if (camera::buttonState == office::ButtonState::Up) {
                camera::system::left();
            }
            camera::buttonState = office::ButtonState::Held;
            break;

        case PSP_CTRL_RIGHT:
            if (camera::buttonState == office::ButtonState::Up) {
                camera::system::right();
            }
            camera::buttonState = office::ButtonState::Held;
            break;

        default:
            camera::buttonState = office::ButtonState::Up;
            break;
    }

	if (honkPressed && !camera::isUsing && office::easterEgg::inHonkZone) {
		sfx::office::playHonk();
	}

    reseted = false;
}

void handleCustomNightState(SceCtrlData ctrlData) {
    customnight::render::renderHeads();
    customnight::render::renderReticle();
    customnight::render::renderInstructions();
    customnight::render::renderTitle();
    customnight::render::renderNames();
    customnight::render::renderArrows();
    customnight::render::renderText();
    customnight::render::renderLevels();
    customnight::render::renderActions();
    customnight::render::renderGoldenFreddy();

    customnight::reticle::updatePosition();

    if (transition::active()) {
        resetMain();
        return;
    }

    if (cursorMoveTime <= 0) {
        switch (ctrlData.Buttons) {
            case PSP_CTRL_RTRIGGER:
                customnight::reticle::moveReticleRight();
                cursorMoveTime = 10;
                break;

            case PSP_CTRL_LTRIGGER:
                customnight::reticle::moveReticleLeft();
                cursorMoveTime = 10;
                break;

            case PSP_CTRL_RIGHT:
                customnight::edit::plus();
                cursorMoveTime = 10;
                break;

            case PSP_CTRL_LEFT:
                customnight::edit::minus();
                cursorMoveTime = 10;
                break;

            case PSP_CTRL_CROSS:
                customnight::actions::create();
                cursorMoveTime = 10;
                break;

            case PSP_CTRL_CIRCLE:
                customnight::actions::exit();
                cursorMoveTime = 10;
                break;

            default:
                break;
        }
    } else {
        cursorMoveTime -= 1;
    }

    resetMain();
}

void handleSixAmState(){
    sixam::render::renderSixAm();
    sixam::animate::wait();
    sixam::next::wait();

    resetMain();
}

void handleJumpscareState(){
    animatronic::finishPendingUnload();

	const int wj = (int)sprite::n_jumpscare::whichJumpscare;
	const bool showOfficeUi = (wj != 1 && wj != 6);

	if (showOfficeUi){
		timegame::update::updateTime();
		if (!state::isJumpscare){
			reseted = false;
			return;
		}
	}

	jumpscare::render::renderJumpscare();

	if (showOfficeUi){
		if (camera::closing) camera::animation::closeCams();
		camera::render::renderCamFlip();
		if (camera::isUsing && sprite::UI::office::loaded && (!mixerIsLowMem() || (animatronic::foxy::position != 3 && animatronic::foxy::position != 4))){
			renderCurvedCamera();
		}
		camera::n_static::renderStatic();
		camera::n_static::animateStatic();
		camera::n_static2::render();
		camera::n_static2::animate();
		camera::render::renderUi();

		power::render::renderPowerLeft();
		timegame::render::renderTime();

		if (call::muteButtonVisible){
			drawSpriteAlphaScaled(0, 0, 147, 31, sprite::UI::office::muteCall, 20, 15, 0, 0.5f);
		}
	}

    jumpscare::animate::animateJumpscare();
    reseted = false;
}

void handleEndingState(){
    ending::render::renderEnding();
    ending::wait::waitForFrames();

    resetMain();
}

void handleDeadState(){
    if (!dead::showingGameOver) {
		dead::n_static::renderStatic();
		dead::n_static::animateStatic();
	}
	else if (dead::n_goldenEgg::triggered) {
		dead::n_goldenEgg::render();
	}
	else {
		dead::n_gameOver::render();
	}

    dead::wait::waitForFrames();

    resetMain();
}

void handleState(SceCtrlData ctrlData){
    if (state::isWarning){
        handleWarningState(ctrlData);
    }
    else if (state::isMenu){
        handleMenuState(ctrlData);
    }
    else if (state::isNewspaper){
        handleNewspaperState(ctrlData);
    }
    else if (state::isNightinfo){
        handleNightInfoState();
    }
	else if (state::isNightload){
		handleNightloadState();
	}
    else if (state::isOffice){
        handleOfficeState(ctrlData);
    }
    else if (state::isCustomNight){
        handleCustomNightState(ctrlData);
    }
    else if (state::isSixAm){
        handleSixAmState();
    }
    else if (state::isJumpscare){
        handleJumpscareState();
    }
    else if (state::isEnding){
        handleEndingState();
    }
    else if (state::isDead){
        handleDeadState();
    }
    else if (state::isRare){
        handleRareState();
    }
}

auto main() -> int {
    SceCtrlData ctrlData;

    initEngine();
    initGame();

    u64 realTick = 0;
    u64 lastRealTick = 0;
    u64 pausedTicks = 0;

    while(true){
        sceCtrlReadBufferPositive(&ctrlData, 1);
        sceRtcGetCurrentTick(&realTick);
        if (pauseActive) pausedTicks += realTick - lastRealTick;
        lastRealTick = realTick;
        g_frameTick = realTick - pausedTicks;

        guMemoryUsed = 0;
		sprite::UI::office::flushRetiredImages();
		sceGuStart(GU_DIRECT, DisplayList);
		guFrameOpen = true;
		guHasDraws = false;

        sceGuClearColor(0x000000);
        sceGuClear(GU_COLOR_BUFFER_BIT);

        handleState(ctrlData);
        transition::render();

        int sel = ((ctrlData.Buttons & PSP_CTRL_LTRIGGER) && (ctrlData.Buttons & PSP_CTRL_UP)) ? 1 : 0;
        if (sel && !dbgSelectPrev) guDebugOn = !guDebugOn;
        dbgSelectPrev = sel;

        if (guDebugOn){
            initDebugFont();
			drawRect(2, 2, 72, 66, 0xC0000000);
            int listBytes = sceGuCheckList();
            char buf[32];
            snprintf(buf, sizeof(buf), "%d%% %dK", listBytes * 100 / 65536, listBytes / 1024);
            drawDebugText(6, 6, buf);
            snprintf(buf, sizeof(buf), "V %dK", (int)(guMemoryUsed / 1024));
            drawDebugText(6, 18, buf);
            snprintf(buf, sizeof(buf), "F %dK", (int)(sceKernelTotalFreeMemSize() / 1024));
            drawDebugText(6, 30, buf);
            snprintf(buf, sizeof(buf), "R %dK", imageRamAlloc / 1024);
            drawDebugText(6, 42, buf);
            snprintf(buf, sizeof(buf), "M %dK", availableVRam / 1024);
            drawDebugText(6, 54, buf);
        }

		guFrameOpen = false;
		sceGuFinish();
		sceGuSync(0, 0);

		sceDisplayWaitVblankStart();

		drawTarget = sceGuSwapBuffers();
    }
}