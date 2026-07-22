// <================ Bank CrownLedger — Raylib UI (flat minimal) ================>
// Earthy palette: cream background, sage + terracotta accents, dark-brown ink.
// ATM-style tile grid home (like a real ATM screen), rigid layout, sharp corners.
// Everything scales with the window (font, chrome, tiles) — resize or fullscreen.
// Features: fast-cash presets, greeting + live clock, receipt export.
// Build: make gui

#include "raylib.h"
#include "atm_logic.h"
#include <cstring>
#include <cstdio>
#include <ctime>
#if defined(_WIN32)
    #include <direct.h>
    #define MKDIR(p) _mkdir(p)
#else
    #include <sys/stat.h>
    #define MKDIR(p) mkdir(p, 0755)
#endif

// <---- palette (from the reference swatch) ---->
const Color CREAM   = {246, 238, 221, 255};   // #F6EEDD  background
const Color PAPER   = {252, 247, 235, 255};   // #FCF7EB  panels / tiles
const Color SAGE    = {169, 188, 148, 255};   // #A9BC94  secondary accent
const Color TERRA   = {162, 101,  60, 255};   // #A2653C  primary accent
const Color TERRA_H = {184, 122,  78, 255};   //          primary hover
const Color INK     = { 58,  36,  24, 255};   // #3A2418  text
const Color DIM     = {138, 122, 106, 255};   // #8A7A6A  secondary text
const Color LINE    = {214, 202, 180, 255};   // #D6CAB4  borders
const Color DARK    = { 46,  28,  18, 255};   // #2E1C12  topbar / message bar
const Color GOOD    = {107, 143,  94, 255};   // deep sage
const Color BAD     = {169,  63,  46, 255};   // brick red
const Color WARN    = {201, 138,  43, 255};   // amber

// <---- screens ---->
enum Screen {
	SC_WELCOME, SC_LOGIN, SC_ADMIN_LOGIN,
	SC_HOME, SC_BALANCE, SC_AMOUNT, SC_TRANSFER, SC_HISTORY, SC_CHANGE_PIN,
	SC_MANAGER, SC_OPEN_ACC, SC_ACC_LIST, SC_ACC_ACTION
};

// <---- icons (code-drawn) ---->
enum IconId {
	IC_NONE, IC_WITHDRAW, IC_DEPOSIT, IC_BALANCE, IC_TRANSFER,
	IC_STATEMENT, IC_PIN, IC_LOGOUT, IC_FAST,
	IC_OPENACC, IC_LIST, IC_CLOSE, IC_UNLOCK
};

// <---- app state ---->
Screen screen = SC_WELCOME;
long long sessionIndex = -1;
bool isManager = false;
long long pinAttempts = 0;

char inAccount[16] = "";
char inPin[8] = "";
char inPin2[8] = "";
char inAmount[16] = "";
int  focusField = 0;
int  amountMode = 0;                 // 1=withdraw 2=deposit

enum MsgKind { MSG_NONE, MSG_OK, MSG_ERR, MSG_WARN };
char message[128] = "";
MsgKind msgKind = MSG_NONE;
double messageUntil = 0;

Font gFont, gFontB;   // regular + bold (headings, values, buttons)
Sound sClick, sType, sSuccess, sError;

// <---- per-frame layout globals (all scale with the window) ---->
float S = 1.0f;      // ui scale
int   gTB = 48;      // topbar height
int   gIB = 40;      // info strip height
int   gMB = 48;      // message bar height

// <---- text helpers ---->
void T(const char* s, float x, float y, float size, Color c) {
	DrawTextEx(gFont, s, {x, y}, size, size * 0.02f, c);
}
float TW(const char* s, float size) {
	return MeasureTextEx(gFont, s, size, size * 0.02f).x;
}
void TCenter(const char* s, float cx, float y, float size, Color c) {
	T(s, cx - TW(s, size) / 2, y, size, c);
}
// bold variants — use for headings, labels on buttons/tiles, and key numbers
void TB(const char* s, float x, float y, float size, Color c) {
	DrawTextEx(gFontB, s, {x, y}, size, size * 0.02f, c);
}
float TWB(const char* s, float size) {
	return MeasureTextEx(gFontB, s, size, size * 0.02f).x;
}
void TCenterB(const char* s, float cx, float y, float size, Color c) {
	TB(s, cx - TWB(s, size) / 2, y, size, c);
}

void set_message(const char* text, MsgKind kind) {
	snprintf(message, sizeof(message), "%s", text);
	msgKind = kind;
	messageUntil = GetTime() + 3.0;
	if (kind == MSG_OK)  PlaySound(sSuccess);
	else                 PlaySound(sError);
}

// <---- receipt export ---->
void save_receipt(const char* type, long long acc, long long other, long long amount, long long newBal) {
	MKDIR("receipts");
	static int counter = 0;
	counter++;
	time_t now = time(NULL);
	tm* lt = localtime(&now);
	char name[96], date[64];
	strftime(date, sizeof(date), "%d %b %Y %H:%M:%S", lt);
	snprintf(name, sizeof(name), "receipts/receipt_%lld_%02d%02d%02d_%d.txt",
	         acc, lt->tm_hour, lt->tm_min, lt->tm_sec, counter);
	FILE* f = fopen(name, "w");
	if (!f) return;
	fprintf(f, "  BANK CROWNLEDGER - TRANSACTION RECEIPT\n");
	fprintf(f, "------------------------------------------\n");
	fprintf(f, "  DATE:      %s\n", date);
	fprintf(f, "  TYPE:      %s\n", type);
	fprintf(f, "  ACCOUNT:   %lld\n", acc);
	if (other != 0 && other != acc)
		fprintf(f, "  PARTY:     %lld\n", other);
	fprintf(f, "  AMOUNT:    %lld\n", amount);
	fprintf(f, "  BALANCE:   %lld\n", newBal);
	fprintf(f, "------------------------------------------\n");
	fprintf(f, "  WHERE INNOVATION MEETS TRUST\n");
	fclose(f);
}

// <---- code-drawn icons (line style) ---->
void DrawIcon(int id, float x, float y, float s, Color c) {
	float th = (2.2f * S < 2.0f) ? 2.0f : 2.2f * S;
	switch (id) {
	case IC_WITHDRAW: {   // banknote + arrow down (cash out)
		Rectangle n = {x - s, y - s * 0.75f, 2 * s, s * 1.1f};
		DrawRectangleLinesEx(n, th, c);
		DrawCircleLines((int)x, (int)(y - s * 0.2f), s * 0.24f, c);
		DrawLineEx({x, y + s * 0.55f}, {x, y + s * 1.05f}, th, c);
		DrawTriangle({x - s * 0.28f, y + s * 0.95f}, {x + s * 0.28f, y + s * 0.95f}, {x, y + s * 1.35f}, c);
	} break;
	case IC_DEPOSIT: {    // banknote + arrow up (cash in)
		Rectangle n = {x - s, y - s * 0.75f, 2 * s, s * 1.1f};
		DrawRectangleLinesEx(n, th, c);
		DrawCircleLines((int)x, (int)(y - s * 0.2f), s * 0.24f, c);
		DrawLineEx({x, y + s * 1.35f}, {x, y + s * 0.85f}, th, c);
		DrawTriangle({x, y + s * 0.55f}, {x - s * 0.28f, y + s * 0.95f}, {x + s * 0.28f, y + s * 0.95f}, c);
	} break;
	case IC_BALANCE: {    // wallet
		Rectangle w = {x - s, y - s * 0.7f, 2 * s, s * 1.5f};
		DrawRectangleLinesEx(w, th, c);
		Rectangle tab = {x + s * 0.35f, y - s * 0.15f, s * 0.65f, s * 0.5f};
		DrawRectangleLinesEx(tab, th, c);
		DrawCircle((int)(x + s * 0.62f), (int)(y + s * 0.1f), th, c);
	} break;
	case IC_TRANSFER: {   // opposing arrows
		DrawLineEx({x - s, y - s * 0.4f}, {x + s * 0.5f, y - s * 0.4f}, th, c);
		DrawTriangle({x + s * 0.4f, y - s * 0.75f}, {x + s * 0.4f, y - s * 0.05f}, {x + s, y - s * 0.4f}, c);
		DrawLineEx({x + s, y + s * 0.5f}, {x - s * 0.5f, y + s * 0.5f}, th, c);
		DrawTriangle({x - s * 0.4f, y + s * 0.15f}, {x - s, y + s * 0.5f}, {x - s * 0.4f, y + s * 0.85f}, c);
	} break;
	case IC_STATEMENT: {  // document with lines
		Rectangle d = {x - s * 0.75f, y - s, s * 1.5f, 2 * s};
		DrawRectangleLinesEx(d, th, c);
		for (int i = 0; i < 3; i++)
			DrawLineEx({x - s * 0.45f, y - s * 0.5f + i * s * 0.5f}, {x + s * 0.45f, y - s * 0.5f + i * s * 0.5f}, th, c);
	} break;
	case IC_PIN: {        // keypad dots
		for (int r = 0; r < 3; r++)
			for (int col = 0; col < 3; col++)
				DrawCircle((int)(x + (col - 1) * s * 0.7f), (int)(y + (r - 1) * s * 0.7f), s * 0.16f, c);
	} break;
	case IC_LOGOUT: {     // door + arrow out
		DrawLineEx({x - s * 0.2f, y - s}, {x - s, y - s}, th, c);
		DrawLineEx({x - s, y - s}, {x - s, y + s}, th, c);
		DrawLineEx({x - s, y + s}, {x - s * 0.2f, y + s}, th, c);
		DrawLineEx({x - s * 0.3f, y}, {x + s * 0.6f, y}, th, c);
		DrawTriangle({x + s * 0.5f, y - s * 0.35f}, {x + s * 0.5f, y + s * 0.35f}, {x + s * 1.1f, y}, c);
	} break;
	case IC_FAST: {       // lightning bolt
		DrawTriangle({x + s * 0.4f, y - s}, {x - s * 0.6f, y + s * 0.2f}, {x + s * 0.05f, y + s * 0.2f}, c);
		DrawTriangle({x - s * 0.4f, y + s}, {x + s * 0.6f, y - s * 0.2f}, {x - s * 0.05f, y - s * 0.2f}, c);
	} break;
	case IC_OPENACC: {    // card + plus
		Rectangle d = {x - s, y - s * 0.65f, s * 1.6f, s * 1.3f};
		DrawRectangleLinesEx(d, th, c);
		DrawLineEx({x + s * 0.55f, y - s * 0.35f}, {x + s * 0.55f, y + s * 0.55f}, th, c);
		DrawLineEx({x + s * 0.1f, y + s * 0.1f}, {x + s, y + s * 0.1f}, th, c);
	} break;
	case IC_LIST: {       // list bars
		for (int i = 0; i < 3; i++) {
			DrawCircle((int)(x - s * 0.8f), (int)(y + (i - 1) * s * 0.65f), s * 0.12f, c);
			DrawLineEx({x - s * 0.45f, y + (i - 1) * s * 0.65f}, {x + s * 0.9f, y + (i - 1) * s * 0.65f}, th, c);
		}
	} break;
	case IC_CLOSE: {      // square + X
		Rectangle d = {x - s * 0.85f, y - s * 0.85f, s * 1.7f, s * 1.7f};
		DrawRectangleLinesEx(d, th, c);
		DrawLineEx({x - s * 0.4f, y - s * 0.4f}, {x + s * 0.4f, y + s * 0.4f}, th, c);
		DrawLineEx({x - s * 0.4f, y + s * 0.4f}, {x + s * 0.4f, y - s * 0.4f}, th, c);
	} break;
	case IC_UNLOCK: {     // open padlock
		Rectangle b = {x - s * 0.75f, y - s * 0.1f, s * 1.5f, s * 1.1f};
		DrawRectangleLinesEx(b, th, c);
		DrawRing({x, y - s * 0.1f}, s * 0.45f, s * 0.45f + th, 180, 300, 24, c);
		DrawCircle((int)x, (int)(y + s * 0.42f), s * 0.14f, c);
	} break;
	default: break;
	}
}

// <---- widgets ---->
bool Button(Rectangle r, const char* label, bool primary) {
	Vector2 m = GetMousePosition();
	bool hover = CheckCollisionPointRec(m, r);
	if (primary) {
		DrawRectangleRec(r, hover ? TERRA_H : TERRA);
	} else {
		DrawRectangleRec(r, hover ? Color{238, 231, 210, 255} : PAPER);
		DrawRectangleLinesEx(r, 1, hover ? TERRA : LINE);
	}
	float fs = 21 * S;
	TB(label, r.x + (r.width - TWB(label, fs)) / 2, r.y + (r.height - fs) / 2 - 1 * S,
	  fs, primary ? CREAM : INK);
	bool clicked = hover && IsMouseButtonPressed(MOUSE_LEFT_BUTTON);
	if (clicked) PlaySound(sClick);
	return clicked;
}

// ATM tile: icon on top, label below (like the reference ATM screen)
bool Tile(Rectangle r, const char* label, int icon, bool primary) {
	Vector2 m = GetMousePosition();
	bool hover = CheckCollisionPointRec(m, r);
	if (primary) {
		DrawRectangleRec(r, hover ? TERRA_H : TERRA);
	} else {
		DrawRectangleRec(r, hover ? Color{238, 231, 210, 255} : PAPER);
		DrawRectangleLinesEx(r, 1, hover ? TERRA : LINE);
	}
	Color ic = primary ? CREAM : INK;
	float isz = ((r.width < r.height) ? r.width : r.height) * 0.14f;
	DrawIcon(icon, r.x + r.width / 2, r.y + r.height * 0.38f, isz, ic);
	float fs = 17 * S;
	TCenterB(label, r.x + r.width / 2, r.y + r.height * 0.70f, fs, ic);
	bool clicked = hover && IsMouseButtonPressed(MOUSE_LEFT_BUTTON);
	if (clicked) PlaySound(sClick);
	return clicked;
}

void Field(Rectangle r, const char* label, char* buf, bool masked, int id) {
	Vector2 m = GetMousePosition();
	if (CheckCollisionPointRec(m, r) && IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) focusField = id;
	bool focused = (focusField == id);
	DrawRectangleRec(r, PAPER);
	DrawRectangleLinesEx(r, focused ? 2 : 1, focused ? TERRA : LINE);
	T(label, r.x, r.y - 25 * S, 14 * S, DIM);
	char shown[24];
	if (masked) {
		int n = (int)strlen(buf);
		for (int i = 0; i < n && i < 23; i++) shown[i] = '*';
		shown[(n < 23) ? n : 23] = 0;
	} else {
		snprintf(shown, sizeof(shown), "%s", buf);
	}
	float fs = 23 * S;
	TB(shown, r.x + 14 * S, r.y + (r.height - fs) / 2, fs, INK);
	if (focused && ((int)(GetTime() * 2) % 2 == 0)) {
		DrawRectangle((int)(r.x + 14 * S + TWB(shown, fs) + 3), (int)(r.y + r.height * 0.25f),
		              (int)(2 * S < 2 ? 2 : 2 * S), (int)(r.height * 0.5f), TERRA);
	}
}

void TypeInto(char* buf, int maxLen) {
	int key = GetCharPressed();
	while (key > 0) {
		if (key >= '0' && key <= '9' && (int)strlen(buf) < maxLen) {
			int n = (int)strlen(buf);
			buf[n] = (char)key; buf[n + 1] = 0;
			PlaySound(sType);
		}
		key = GetCharPressed();
	}
	if (IsKeyPressed(KEY_BACKSPACE) && strlen(buf) > 0) {
		buf[strlen(buf) - 1] = 0;
		PlaySound(sType);
	}
}

void clear_inputs() {
	inAccount[0] = inPin[0] = inPin2[0] = inAmount[0] = 0;
	focusField = 0;
}

long long to_ll(const char* s) {
	long long v = 0;
	for (int i = 0; s[i]; i++) v = v * 10 + (s[i] - '0');
	return v;
}

// <---- chrome ---->
void TopBar(const char* section, int sw) {
	DrawRectangle(0, 0, sw, gTB, DARK);
	// brand bold, section regular+dim — clear hierarchy, pure ASCII
	float bx = 20 * S;
	TB("BANK CROWNLEDGER", bx, (gTB - 19 * S) / 2, 19 * S, CREAM);
	bx += TWB("BANK CROWNLEDGER", 19 * S) + 16 * S;
	T(section, bx, (gTB - 18 * S) / 2, 18 * S, Color{200, 186, 165, 255});

	// live clock
	time_t now = time(NULL);
	char clk[48];
	strftime(clk, sizeof(clk), "%H:%M   %d %b %Y", localtime(&now));
	for (int i = 0; clk[i]; i++) if (clk[i] >= 'a' && clk[i] <= 'z') clk[i] -= 32;
	float fbW = gTB - 12 * S;
	T(clk, sw - fbW - 24 * S - TW(clk, 16 * S), (gTB - 16 * S) / 2, 16 * S, Color{200, 186, 165, 255});

	// fullscreen button (also F11)
	Rectangle fb = {(float)sw - fbW - 6 * S, 6 * S, fbW, fbW};
	Vector2 m = GetMousePosition();
	bool hover = CheckCollisionPointRec(m, fb);
	if (hover) DrawRectangleRec(fb, Color{66, 44, 30, 255});
	DrawRectangleLinesEx(fb, 1, hover ? CREAM : Color{110, 88, 70, 255});
	Color ic = hover ? CREAM : Color{200, 186, 165, 255};
	float q = fbW * 0.22f, l = fbW * 0.20f, t = (2 * S < 2) ? 2 : 2 * S;
	float x = fb.x, y = fb.y;
	DrawRectangle((int)(x + q), (int)(y + q), (int)l, (int)t, ic); DrawRectangle((int)(x + q), (int)(y + q), (int)t, (int)l, ic);
	DrawRectangle((int)(x + fbW - q - l), (int)(y + q), (int)l, (int)t, ic); DrawRectangle((int)(x + fbW - q - t), (int)(y + q), (int)t, (int)l, ic);
	DrawRectangle((int)(x + q), (int)(y + fbW - q - t), (int)l, (int)t, ic); DrawRectangle((int)(x + q), (int)(y + fbW - q - l), (int)t, (int)l, ic);
	DrawRectangle((int)(x + fbW - q - l), (int)(y + fbW - q - t), (int)l, (int)t, ic); DrawRectangle((int)(x + fbW - q - t), (int)(y + fbW - q - l), (int)t, (int)l, ic);
	if ((hover && IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) || IsKeyPressed(KEY_F11)) {
		PlaySound(sClick);
		ToggleBorderlessWindowed();
	}
}

void InfoStrip(int sw) {
	if (sessionIndex < 0 || isManager) return;
	DrawRectangle(0, gTB, sw, gIB, Color{240, 230, 208, 255});
	DrawRectangle(0, gTB + gIB - 1, sw, 1, LINE);
	char acc[48], bal[48];
	snprintf(acc, sizeof(acc), "ACC %lld", g_account[sessionIndex]);
	snprintf(bal, sizeof(bal), "%lld", g_balance[sessionIndex]);
	T(acc, 20 * S, gTB + (gIB - 17 * S) / 2, 17 * S, DIM);
	float bx = sw - TWB(bal, 18 * S) - 20 * S;
	TB(bal, bx, gTB + (gIB - 18 * S) / 2, 18 * S, INK);
	T("BALANCE", bx - TW("BALANCE", 14 * S) - 10 * S, gTB + (gIB - 14 * S) / 2, 14 * S, DIM);
}

void MessageBar(int sw, int sh) {
	DrawRectangle(0, sh - gMB, sw, gMB, DARK);
	if (GetTime() >= messageUntil || msgKind == MSG_NONE) return;
	Color c = (msgKind == MSG_OK) ? GOOD : (msgKind == MSG_ERR) ? BAD : WARN;
	DrawRectangle(0, sh - gMB, (int)(5 * S), gMB, c);
	float ms = 11 * S;
	DrawRectangle((int)(22 * S), (int)(sh - gMB / 2.0f - ms / 2), (int)ms, (int)ms, c);
	TB(message, 46 * S, sh - gMB + (gMB - 18 * S) / 2.0f, 18 * S, CREAM);
}

const char* greeting() {
	time_t now = time(NULL);
	int h = localtime(&now)->tm_hour;
	if (h < 12) return "GOOD MORNING";
	if (h < 17) return "GOOD AFTERNOON";
	return "GOOD EVENING";
}

int main() {
	SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_MSAA_4X_HINT);
	InitWindow(1080, 680, "Bank CrownLedger");
	SetTargetFPS(60);
	SetExitKey(KEY_NULL);
	InitAudioDevice();

	gFont = LoadFontEx("assets/fonts/Inter-Regular.ttf", 96, NULL, 0);
	gFontB = LoadFontEx("assets/fonts/Inter-Bold.ttf", 96, NULL, 0);
	SetTextureFilter(gFont.texture, TEXTURE_FILTER_BILINEAR);
	SetTextureFilter(gFontB.texture, TEXTURE_FILTER_BILINEAR);
	sClick   = LoadSound("assets/sfx/click.wav");
	sType    = LoadSound("assets/sfx/type.wav");
	sSuccess = LoadSound("assets/sfx/success.wav");
	sError   = LoadSound("assets/sfx/error.wav");

	load_accounts();
	load_transactions();

	while (!WindowShouldClose()) {
		int sw = GetScreenWidth(), sh = GetScreenHeight();
		// scale everything with the window
		S = ((float)sw / 1080.0f < (float)sh / 680.0f) ? (float)sw / 1080.0f : (float)sh / 680.0f;
		if (S < 0.55f) S = 0.55f;
		gTB = (int)(48 * S); gIB = (int)(40 * S); gMB = (int)(48 * S);

		float cx = sw / 2.0f;
		float top = (float)gTB + ((sessionIndex >= 0 && !isManager) ? gIB : 0);
		float contentH = sh - top - gMB;
		// centerY(blockH): vertical center of the content area
		#define CENTERY(blockH) (top + (contentH - (blockH)) / 2.0f)

		BeginDrawing();
		ClearBackground(CREAM);

		switch (screen) {

		// <==================== WELCOME ====================>
		case SC_WELCOME: {
			TopBar("WELCOME", sw);
			float bh = 60 * S, bw = 360 * S, gap = 18 * S;
			float block = 52 * S + 26 * S + 40 * S + 3 * bh + 2 * gap;
			float y = CENTERY(block);
			TCenterB("BANK CROWNLEDGER", cx, y, 54 * S, INK);
			TCenter("WHERE INNOVATION MEETS TRUST", cx, y + 66 * S, 16 * S, DIM);
			y += 52 * S + 26 * S + 40 * S;
			if (Button({cx - bw / 2, y, bw, bh}, "CUSTOMER", true))              { clear_inputs(); pinAttempts = 0; screen = SC_LOGIN; }
			if (Button({cx - bw / 2, y + bh + gap, bw, bh}, "MANAGER", false))   { clear_inputs(); screen = SC_ADMIN_LOGIN; }
			if (Button({cx - bw / 2, y + 2 * (bh + gap), bw, bh}, "EXIT", false)) { EndDrawing(); CloseWindow(); return 0; }
		} break;

		// <==================== CUSTOMER LOGIN ====================>
		case SC_LOGIN: {
			TopBar("CUSTOMER LOGIN", sw);
			float fw = 400 * S, fh = 56 * S;
			float block = 2 * (fh + 44 * S) + 56 * S + 18 * S + 48 * S;
			float y = CENTERY(block) + 25 * S;
			Field({cx - fw / 2, y, fw, fh}, "ACCOUNT NUMBER", inAccount, false, 0);
			Field({cx - fw / 2, y + fh + 44 * S, fw, fh}, "PIN (4 DIGITS)", inPin, true, 1);
			TypeInto(focusField == 0 ? inAccount : inPin, focusField == 0 ? 10 : 4);
			if (IsKeyPressed(KEY_TAB)) focusField = 1 - focusField;

			float by = y + 2 * (fh + 44 * S);
			bool go = Button({cx - fw / 2, by, fw, 56 * S}, "LOG IN", true) || IsKeyPressed(KEY_ENTER);
			if (Button({cx - fw / 2, by + 74 * S, fw, 48 * S}, "BACK", false) || IsKeyPressed(KEY_ESCAPE)) screen = SC_WELCOME;
			if (go) {
				long long idx = -1;
				AtmResult r = atm_login(to_ll(inAccount), to_ll(inPin), idx);
				if (r == ATM_OK) {
					sessionIndex = idx; isManager = false; pinAttempts = 0;
					screen = SC_HOME;
					set_message("LOGIN SUCCESSFUL", MSG_OK);
				}
				else if (r == ATM_ERR_NOT_FOUND) set_message("NO SUCH ACCOUNT EXISTS", MSG_ERR);
				else if (r == ATM_ERR_CLOSED)    set_message("THIS ACCOUNT IS CLOSED", MSG_ERR);
				else if (r == ATM_ERR_LOCKED)    set_message("ACCOUNT LOCKED - CONTACT MANAGER", MSG_ERR);
				else if (r == ATM_ERR_WRONG_PIN) {
					pinAttempts++;
					if (pinAttempts >= 3) {
						lock_account(idx);
						set_message("3 WRONG PINS - ACCOUNT LOCKED. CONTACT MANAGER", MSG_ERR);
						pinAttempts = 0;
						screen = SC_WELCOME;
					} else {
						char m[64];
						snprintf(m, sizeof(m), "WRONG PIN - %lld ATTEMPT(S) REMAINING", 3 - pinAttempts);
						set_message(m, MSG_WARN);
					}
				}
				inPin[0] = 0;
			}
		} break;

		// <==================== CUSTOMER HOME (ATM tile grid) ====================>
		case SC_HOME: {
			bool active = (g_status[sessionIndex] == 'A');
			TopBar(active ? "HOME" : "HOME (DEACTIVATED)", sw);
			InfoStrip(sw);

			float gw = 940 * S;                       // grid width
			if (gw > sw - 60 * S) gw = sw - 60 * S;
			float gx0 = cx - gw / 2;
			float headH = 74 * S, gap = 14 * S;
			float tileH = 150 * S, gridH = 2 * tileH + gap;
			float block = headH + 20 * S + gridH;
			float y = CENTERY(block);

			// greeting header — big bold greeting, small dim subtitle
			TB(greeting(), gx0, y, 40 * S, INK);
			T("PLEASE SELECT YOUR TRANSACTION", gx0, y + 50 * S, 15 * S, DIM);
			float gy = y + headH + 20 * S;

			if (active) {
				// left column: two primary tiles (like the reference)
				float lw = gw * 0.28f;
				if (Tile({gx0, gy, lw, tileH}, "MONEY WITHDRAWAL", IC_WITHDRAW, true))          { clear_inputs(); amountMode = 1; screen = SC_AMOUNT; }
				if (Tile({gx0, gy + tileH + gap, lw, tileH}, "MONEY DEPOSIT", IC_DEPOSIT, true)) { clear_inputs(); amountMode = 2; screen = SC_AMOUNT; }
				// right 3x2 grid
				float rw = (gw - lw - 3 * gap) / 3;
				float x1 = gx0 + lw + gap;
				if (Tile({x1, gy, rw, tileH}, "BALANCE INQUIRY", IC_BALANCE, false))                 { screen = SC_BALANCE; }
				if (Tile({x1 + rw + gap, gy, rw, tileH}, "INTERNAL TRANSFER", IC_TRANSFER, false))   { clear_inputs(); screen = SC_TRANSFER; }
				if (Tile({x1 + 2 * (rw + gap), gy, rw, tileH}, "MINI STATEMENT", IC_STATEMENT, false)) { load_transactions(); screen = SC_HISTORY; }
				if (Tile({x1, gy + tileH + gap, rw, tileH}, "PIN CHANGE", IC_PIN, false))            { clear_inputs(); screen = SC_CHANGE_PIN; }
				if (Tile({x1 + rw + gap, gy + tileH + gap, rw, tileH}, "FAST CASH", IC_FAST, false)) { clear_inputs(); amountMode = 1; screen = SC_AMOUNT; }
				if (Tile({x1 + 2 * (rw + gap), gy + tileH + gap, rw, tileH}, "EXIT / LOG OUT", IC_LOGOUT, false)) { sessionIndex = -1; screen = SC_WELCOME; }
			} else {
				T("YOUR ACCOUNT IS DEACTIVATED - BALANCE VIEW ONLY", gx0, gy, 18 * S, WARN);
				float rw = (gw - gap) / 2;
				if (Tile({gx0, gy + 40 * S, rw, tileH}, "BALANCE INQUIRY", IC_BALANCE, false)) { screen = SC_BALANCE; }
				if (Tile({gx0 + rw + gap, gy + 40 * S, rw, tileH}, "EXIT / LOG OUT", IC_LOGOUT, false)) { sessionIndex = -1; screen = SC_WELCOME; }
			}
		} break;

		// <==================== BALANCE ====================>
		case SC_BALANCE: {
			TopBar("BALANCE INQUIRY", sw);
			InfoStrip(sw);
			float block = 24 * S + 64 * S + 40 * S + 48 * S;
			float y = CENTERY(block);
			TCenter("AVAILABLE BALANCE", cx, y, 18 * S, DIM);
			char bal[48];
			snprintf(bal, sizeof(bal), "%lld", g_balance[sessionIndex]);
			TCenterB(bal, cx, y + 34 * S, 72 * S, INK);
			if (Button({cx - 100 * S, y + 34 * S + 72 * S + 40 * S, 200 * S, 48 * S}, "BACK", false) || IsKeyPressed(KEY_ESCAPE)) screen = SC_HOME;
		} break;

		// <==================== WITHDRAW / DEPOSIT ====================>
		case SC_AMOUNT: {
			TopBar(amountMode == 1 ? "MONEY WITHDRAWAL" : "MONEY DEPOSIT", sw);
			InfoStrip(sw);
			float fw = 400 * S, fh = 56 * S;
			bool presets = (amountMode == 1);
			float presetH = presets ? (52 * S + 40 * S) : 0;
			float block = presetH + 25 * S + fh + 20 * S + 56 * S + 68 * S + 48 * S;
			float y = CENTERY(block);

			long long done = -1;   // preset amount clicked
			if (presets) {
				// fast-cash: one tap = instant withdrawal
				const long long amts[4] = {500, 1000, 5000, 10000};
				float pw = (fw - 3 * 10 * S) / 4;
				T("FAST CASH", cx - fw / 2, y - 0 * S, 15 * S, DIM);
				for (int i = 0; i < 4; i++) {
					char lab[16];
					snprintf(lab, sizeof(lab), "%lld", amts[i]);
					if (Button({cx - fw / 2 + i * (pw + 10 * S), y + 22 * S, pw, 52 * S}, lab, false)) done = amts[i];
				}
				y += presetH;
			}
			y += 25 * S;
			Field({cx - fw / 2, y, fw, fh}, presets ? "OR ENTER CUSTOM AMOUNT" : "AMOUNT", inAmount, false, 0);
			TypeInto(inAmount, 12);
			bool go = Button({cx - fw / 2, y + fh + 20 * S, fw, 56 * S},
			                 amountMode == 1 ? "CONFIRM WITHDRAWAL" : "CONFIRM DEPOSIT", true) || IsKeyPressed(KEY_ENTER);
			if (Button({cx - fw / 2, y + fh + 20 * S + 68 * S, fw, 48 * S}, "BACK", false) || IsKeyPressed(KEY_ESCAPE)) screen = SC_HOME;

			if (go && inAmount[0]) done = to_ll(inAmount);
			if (done >= 0) {
				AtmResult r = (amountMode == 1) ? atm_withdraw(sessionIndex, done)
				                                : atm_deposit(sessionIndex, done);
				if (r == ATM_OK) {
					save_receipt(amountMode == 1 ? "WITHDRAWAL" : "DEPOSIT",
					             g_account[sessionIndex], 0, done, g_balance[sessionIndex]);
					set_message("DONE - BALANCE UPDATED - RECEIPT SAVED", MSG_OK);
					screen = SC_HOME;
				}
				else set_message(amountMode == 1 ? "INVALID AMOUNT - EXCEEDS BALANCE" : "INVALID AMOUNT", MSG_ERR);
			}
		} break;

		// <==================== TRANSFER ====================>
		case SC_TRANSFER: {
			TopBar("INTERNAL TRANSFER", sw);
			InfoStrip(sw);
			float fw = 400 * S, fh = 56 * S;
			float block = 2 * (fh + 44 * S) + 56 * S + 68 * S + 48 * S;
			float y = CENTERY(block) + 25 * S;
			Field({cx - fw / 2, y, fw, fh}, "RECIPIENT ACCOUNT", inAccount, false, 0);
			Field({cx - fw / 2, y + fh + 44 * S, fw, fh}, "AMOUNT", inAmount, false, 1);
			TypeInto(focusField == 0 ? inAccount : inAmount, focusField == 0 ? 10 : 12);
			if (IsKeyPressed(KEY_TAB)) focusField = 1 - focusField;
			float by = y + 2 * (fh + 44 * S);
			bool go = Button({cx - fw / 2, by, fw, 56 * S}, "SEND", true) || IsKeyPressed(KEY_ENTER);
			if (Button({cx - fw / 2, by + 74 * S, fw, 48 * S}, "BACK", false) || IsKeyPressed(KEY_ESCAPE)) screen = SC_HOME;
			if (go && inAccount[0] && inAmount[0]) {
				AtmResult r = atm_transfer(sessionIndex, to_ll(inAccount), to_ll(inAmount));
				if (r == ATM_OK) {
					save_receipt("TRANSFER", g_account[sessionIndex], to_ll(inAccount),
					             to_ll(inAmount), g_balance[sessionIndex]);
					set_message("TRANSFER COMPLETE - RECEIPT SAVED", MSG_OK);
					screen = SC_HOME;
				}
				else if (r == ATM_ERR_NOT_FOUND) set_message("RECIPIENT ACCOUNT DOES NOT EXIST", MSG_ERR);
				else if (r == ATM_ERR_CLOSED)    set_message("RECIPIENT ACCOUNT IS CLOSED", MSG_ERR);
				else if (r == ATM_ERR_SELF)      set_message("CANNOT TRANSFER TO YOUR OWN ACCOUNT", MSG_ERR);
				else                             set_message("INVALID AMOUNT - EXCEEDS BALANCE", MSG_ERR);
			}
		} break;

		// <==================== HISTORY ====================>
		case SC_HISTORY: {
			TopBar("MINI STATEMENT", sw);
			InfoStrip(sw);
			long long idxs[T_CAP];
			float rowH = 44 * S;
			long long maxRows = (long long)((contentH - 110 * S) / rowH);
			if (maxRows < 1) maxRows = 1;
			long long n = atm_mini_statement(g_account[sessionIndex], maxRows, idxs);
			float rw = 700 * S;
			float y = top + 30 * S;
			if (n == 0) TCenter("NO RECENT ACTIVITY", cx, y + 30 * S, 18 * S, DIM);
			for (long long i = 0; i < n; i++) {
				long long t = idxs[i];
				float ry = y + i * rowH;
				DrawRectangle((int)(cx - rw / 2), (int)ry, (int)rw, 1, LINE);
				const char* type = (g_tType[t] == 1) ? "WITHDRAWAL" : (g_tType[t] == 2) ? "DEPOSIT"
				                 : (g_tType[t] == 3) ? "TRANSFER OUT" : "TRANSFER IN";
				char line[96];
				if (g_tType[t] == 3)      snprintf(line, sizeof(line), "%s   TO %lld", type, g_tOther[t]);
				else if (g_tType[t] == 4) snprintf(line, sizeof(line), "%s   FROM %lld", type, g_tOther[t]);
				else                      snprintf(line, sizeof(line), "%s", type);
				T(line, cx - rw / 2, ry + 12 * S, 18 * S, INK);
				bool in = (g_tType[t] == 2 || g_tType[t] == 4);
				char amt[32];
				snprintf(amt, sizeof(amt), "%s%lld", in ? "+" : "-", g_tAmount[t]);
				TB(amt, cx + rw / 2 - TWB(amt, 18 * S), ry + 12 * S, 18 * S, in ? GOOD : BAD);
			}
			if (n > 0) DrawRectangle((int)(cx - rw / 2), (int)(y + n * rowH), (int)rw, 1, LINE);
			if (Button({cx - 100 * S, (float)sh - gMB - 66 * S, 200 * S, 48 * S}, "BACK", false) || IsKeyPressed(KEY_ESCAPE)) screen = SC_HOME;
		} break;

		// <==================== CHANGE PIN ====================>
		case SC_CHANGE_PIN: {
			TopBar("PIN CHANGE", sw);
			InfoStrip(sw);
			float fw = 400 * S, fh = 56 * S;
			float block = 2 * (fh + 44 * S) + 56 * S + 68 * S + 48 * S;
			float y = CENTERY(block) + 25 * S;
			Field({cx - fw / 2, y, fw, fh}, "CURRENT PIN", inPin, true, 0);
			Field({cx - fw / 2, y + fh + 44 * S, fw, fh}, "NEW PIN", inPin2, true, 1);
			TypeInto(focusField == 0 ? inPin : inPin2, 4);
			if (IsKeyPressed(KEY_TAB)) focusField = 1 - focusField;
			float by = y + 2 * (fh + 44 * S);
			bool go = Button({cx - fw / 2, by, fw, 56 * S}, "CHANGE PIN", true) || IsKeyPressed(KEY_ENTER);
			if (Button({cx - fw / 2, by + 74 * S, fw, 48 * S}, "BACK", false) || IsKeyPressed(KEY_ESCAPE)) screen = SC_HOME;
			if (go && inPin[0] && inPin2[0]) {
				AtmResult r = atm_change_pin(sessionIndex, to_ll(inPin), to_ll(inPin2));
				if (r == ATM_OK)                 { set_message("PIN CHANGED SUCCESSFULLY", MSG_OK); screen = SC_HOME; }
				else if (r == ATM_ERR_WRONG_PIN) set_message("CURRENT PIN IS WRONG", MSG_ERR);
				else                             set_message("NEW PIN MUST BE DIFFERENT", MSG_ERR);
				inPin[0] = inPin2[0] = 0;
			}
		} break;

		// <==================== ADMIN LOGIN ====================>
		case SC_ADMIN_LOGIN: {
			TopBar("MANAGER LOGIN", sw);
			float fw = 400 * S, fh = 56 * S;
			float block = fh + 44 * S + 56 * S + 68 * S + 48 * S;
			float y = CENTERY(block) + 25 * S;
			Field({cx - fw / 2, y, fw, fh}, "ADMIN PIN", inPin, true, 0);
			TypeInto(inPin, 4);
			bool go = Button({cx - fw / 2, y + fh + 30 * S, fw, 56 * S}, "LOG IN", true) || IsKeyPressed(KEY_ENTER);
			if (Button({cx - fw / 2, y + fh + 30 * S + 74 * S, fw, 48 * S}, "BACK", false) || IsKeyPressed(KEY_ESCAPE)) screen = SC_WELCOME;
			if (go && inPin[0]) {
				if (to_ll(inPin) == load_admin_pin()) {
					isManager = true; sessionIndex = -1;
					load_accounts();
					screen = SC_MANAGER;
					set_message("MANAGER LOGIN SUCCESSFUL", MSG_OK);
				} else set_message("WRONG ADMIN PIN", MSG_ERR);
				inPin[0] = 0;
			}
		} break;

		// <==================== MANAGER HOME (tiles) ====================>
		case SC_MANAGER: {
			TopBar("MANAGER", sw);
			float gw = 940 * S;
			if (gw > sw - 60 * S) gw = sw - 60 * S;
			float gx0 = cx - gw / 2;
			float headH = 74 * S, gap = 14 * S;
			float tileH = 150 * S, gridH = 2 * tileH + gap;
			float block = headH + 20 * S + gridH;
			float y = CENTERY(block);

			TB(greeting(), gx0, y, 40 * S, INK);
			T("MANAGER CONTROLS - NAVIGATE, CONTROL, SUCCEED", gx0, y + 50 * S, 15 * S, DIM);
			float gy = y + headH + 20 * S;
			float rw = (gw - 2 * gap) / 3;
			if (Tile({gx0, gy, rw, tileH}, "OPEN ACCOUNT", IC_OPENACC, true))                        { clear_inputs(); screen = SC_OPEN_ACC; }
			if (Tile({gx0 + rw + gap, gy, rw, tileH}, "ALL ACCOUNTS", IC_LIST, false))               { screen = SC_ACC_LIST; }
			if (Tile({gx0 + 2 * (rw + gap), gy, rw, tileH}, "CLOSE / ACTIVATE", IC_CLOSE, false))    { clear_inputs(); screen = SC_ACC_ACTION; }
			if (Tile({gx0, gy + tileH + gap, rw, tileH}, "UNLOCK ALL", IC_UNLOCK, false)) {
				atm_unlock_all();
				set_message("ALL LOCKED ACCOUNTS UNLOCKED", MSG_OK);
			}
			if (Tile({gx0 + rw + gap, gy + tileH + gap, rw, tileH}, "EXIT / LOG OUT", IC_LOGOUT, false)) { isManager = false; screen = SC_WELCOME; }
		} break;

		// <==================== OPEN ACCOUNT ====================>
		case SC_OPEN_ACC: {
			TopBar("OPEN ACCOUNT", sw);
			float fw = 400 * S, fh = 56 * S;
			float block = 2 * (fh + 44 * S) + 56 * S + 68 * S + 48 * S;
			float y = CENTERY(block) + 25 * S;
			Field({cx - fw / 2, y, fw, fh}, "PIN FOR NEW ACCOUNT", inPin, true, 0);
			Field({cx - fw / 2, y + fh + 44 * S, fw, fh}, "INITIAL DEPOSIT", inAmount, false, 1);
			TypeInto(focusField == 0 ? inPin : inAmount, focusField == 0 ? 4 : 12);
			if (IsKeyPressed(KEY_TAB)) focusField = 1 - focusField;
			float by = y + 2 * (fh + 44 * S);
			bool go = Button({cx - fw / 2, by, fw, 56 * S}, "CREATE ACCOUNT", true) || IsKeyPressed(KEY_ENTER);
			if (Button({cx - fw / 2, by + 74 * S, fw, 48 * S}, "BACK", false) || IsKeyPressed(KEY_ESCAPE)) screen = SC_MANAGER;
			if (go && inPin[0]) {
				long long newNo = 0;
				AtmResult r = atm_open_account(to_ll(inPin), inAmount[0] ? to_ll(inAmount) : 0, newNo);
				if (r == ATM_OK) {
					char m[96];
					snprintf(m, sizeof(m), "ACCOUNT %lld CREATED (DEACTIVATED - ACTIVATE TO ENABLE)", newNo);
					set_message(m, MSG_OK);
					screen = SC_MANAGER;
				} else set_message("COULD NOT CREATE ACCOUNT", MSG_ERR);
			}
		} break;

		// <==================== ACCOUNT LIST ====================>
		case SC_ACC_LIST: {
			TopBar("ALL ACCOUNTS", sw);
			float rw = 700 * S, rowH = 44 * S;
			long long maxRows = (long long)((contentH - 110 * S) / rowH);
			if (maxRows < 1) maxRows = 1;
			long long shown = (g_na < maxRows) ? g_na : maxRows;
			float y = top + 30 * S;
			for (long long i = 0; i < shown; i++) {
				float ry = y + i * rowH;
				DrawRectangle((int)(cx - rw / 2), (int)ry, (int)rw, 1, LINE);
				char accs[32], bals[32];
				snprintf(accs, sizeof(accs), "%lld", g_account[i]);
				snprintf(bals, sizeof(bals), "%lld", g_balance[i]);
				const char* st = (g_status[i] == 'A') ? "ACTIVE" : (g_status[i] == 'C') ? "CLOSED"
				               : (g_status[i] == 'L') ? "LOCKED" : "DEACTIVATED";
				Color sc = (g_status[i] == 'A') ? GOOD : (g_status[i] == 'C') ? BAD
				         : (g_status[i] == 'L') ? WARN : DIM;
				TB(accs, cx - rw / 2, ry + 12 * S, 18 * S, INK);
				T(bals, cx - TW(bals, 18 * S) / 2, ry + 12 * S, 18 * S, INK);
				TB(st, cx + rw / 2 - TWB(st, 18 * S), ry + 12 * S, 18 * S, sc);
			}
			if (shown > 0) DrawRectangle((int)(cx - rw / 2), (int)(y + shown * rowH), (int)rw, 1, LINE);
			if (g_na > shown) {
				char more[32];
				snprintf(more, sizeof(more), "+%lld MORE", g_na - shown);
				T(more, cx - rw / 2, y + shown * rowH + 10 * S, 15 * S, DIM);
			}
			if (Button({cx - 100 * S, (float)sh - gMB - 66 * S, 200 * S, 48 * S}, "BACK", false) || IsKeyPressed(KEY_ESCAPE)) screen = SC_MANAGER;
		} break;

		// <==================== CLOSE / TOGGLE ====================>
		case SC_ACC_ACTION: {
			TopBar("CLOSE / ACTIVATE", sw);
			float fw = 400 * S, fh = 56 * S;
			float block = fh + 44 * S + 2 * (56 * S + 16 * S) + 48 * S;
			float y = CENTERY(block) + 25 * S;
			Field({cx - fw / 2, y, fw, fh}, "ACCOUNT NUMBER", inAccount, false, 0);
			TypeInto(inAccount, 10);
			float by = y + fh + 30 * S;
			if (Button({cx - fw / 2, by, fw, 56 * S}, "TOGGLE ACTIVE / DEACTIVATED", true)) {
				char ns = 0;
				AtmResult r = atm_toggle_active(to_ll(inAccount), ns);
				if (r == ATM_OK)              set_message(ns == 'A' ? "ACCOUNT ACTIVATED" : "ACCOUNT DEACTIVATED", MSG_OK);
				else if (r == ATM_ERR_CLOSED) set_message("ACCOUNT IS CLOSED", MSG_ERR);
				else                          set_message("ACCOUNT DOES NOT EXIST", MSG_ERR);
			}
			if (Button({cx - fw / 2, by + 72 * S, fw, 56 * S}, "CLOSE ACCOUNT", false)) {
				AtmResult r = atm_close_account(to_ll(inAccount));
				if (r == ATM_OK)              set_message("ACCOUNT CLOSED", MSG_OK);
				else if (r == ATM_ERR_CLOSED) set_message("ACCOUNT IS ALREADY CLOSED", MSG_WARN);
				else                          set_message("ACCOUNT DOES NOT EXIST", MSG_ERR);
			}
			if (Button({cx - fw / 2, by + 144 * S, fw, 48 * S}, "BACK", false) || IsKeyPressed(KEY_ESCAPE)) screen = SC_MANAGER;
		} break;

		}

		MessageBar(sw, sh);
		EndDrawing();
	}

	UnloadSound(sClick); UnloadSound(sType); UnloadSound(sSuccess); UnloadSound(sError);
	UnloadFont(gFont);
	UnloadFont(gFontB);
	CloseAudioDevice();
	CloseWindow();
	return 0;
}
