/*
 * =============================================================
 *   NHA THAM HIEM VUNG DAT BI AN
 *   Tac gia : [Ten ban]
 *   Mo ta   : Game kham pha ban do voi fog of war, thu thap
 *             chia khoa, co vat va tranh bay de tim loi thoat.
 *
 *   Dieu khien:
 *     W / Mui len   : Di len
 *     S / Mui xuong : Di xuong
 *     A / Mui trai  : Di trai
 *     D / Mui phai  : Di phai
 *     ESC           : Thoat
 * =============================================================
 */

#include <graphics.h>
#include <conio.h>
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <math.h>

/* ---------- Hang so ban do ---------- */
#define TILE          32
#define MAP           40
#define VIEW_W        20
#define VIEW_H        14

/* ---------- Hang so giao dien -------- */
#define HUD_H         32
#define WIN_W         640
#define WIN_H         (VIEW_H*TILE + HUD_H)
#define HUD_Y         (VIEW_H * TILE)

/* ---------- Hang so vat the --------- */
#define MAX_PHONG         8
#define MAX_VAT_PHAM      15
#define MAX_BAY           12
#define SO_CHIA_KHOA_CAN  3
#define CHIA_KHOA         1
#define CO_VAT            2

/* ============================================================
   BIEN TOAN CUC
   ============================================================ */
float nguoiX, nguoiY;
float tocdo = 3.0f;

int mang    = 3;
int mangMax = 3;
int diem    = 0;
int manChoi = 1;

int chiakhoaDaCoSlot = 0;
int covatDaCo        = 0;
int cuaMo            = 0;
int batTuTimer       = 0;

float camX = 0, camY = 0;

int mapData[MAP][MAP];
int daMo[MAP][MAP];

int cuaX, cuaY;

/* ============================================================
   CAU TRUC DU LIEU
   ============================================================ */
typedef struct { int x, y, w, h; } Phong;
Phong phong[MAX_PHONG];
int soPhong = 0;

typedef struct {
    float x, y;
    int   loai;
    int   conLai;
} VatPham;
VatPham vatPham[MAX_VAT_PHAM];

typedef struct {
    float x, y;
    int   hoatDong;
} Bay;
Bay bay[MAX_BAY];

/* ============================================================
   TAO BAN DO DUNGEON NGAU NHIEN
   ============================================================ */
void taoMap() {
    int i, j;
    for (i = 0; i < MAP; i++)
        for (j = 0; j < MAP; j++) {
            mapData[i][j] = 1;
            daMo[i][j]    = 0;
        }

    soPhong = 0;
    for (i = 0; i < MAX_PHONG; i++) {
        int w  = 5 + rand() % 6;
        int h  = 5 + rand() % 6;
        int px = 2 + rand() % (MAP - w - 4);
        int py = 2 + rand() % (MAP - h - 4);

        phong[i].x = px;  phong[i].y = py;
        phong[i].w = w;   phong[i].h = h;
        soPhong++;

        int yy, xx;
        for (yy = py; yy < py + h; yy++)
            for (xx = px; xx < px + w; xx++)
                mapData[yy][xx] = 0;
    }

    /* Noi cac phong bang hanh lang chu L */
    for (i = 1; i < soPhong; i++) {
        int x1 = phong[i-1].x + phong[i-1].w / 2;
        int y1 = phong[i-1].y + phong[i-1].h / 2;
        int x2 = phong[i].x   + phong[i].w   / 2;
        int y2 = phong[i].y   + phong[i].h   / 2;

        while (x1 != x2) { if (x1 < x2) x1++; else x1--; mapData[y1][x1] = 0; }
        while (y1 != y2) { if (y1 < y2) y1++; else y1--; mapData[y1][x1] = 0; }
    }

    nguoiX = (phong[0].x + phong[0].w / 2) * TILE;
    nguoiY = (phong[0].y + phong[0].h / 2) * TILE;

    cuaX = (phong[soPhong-1].x + phong[soPhong-1].w / 2) * TILE;
    cuaY = (phong[soPhong-1].y + phong[soPhong-1].h / 2) * TILE;
    cuaMo = 0;
}

/* ============================================================
   SINH VAT PHAM VA BAY TREN BAN DO
   ============================================================ */
void spawnVatPham() {
    int i;
    for (i = 0; i < MAX_VAT_PHAM; i++) {
        int r  = 1 + rand() % (soPhong - 1);
        int px = phong[r].x + 1 + rand() % (phong[r].w - 2);
        int py = phong[r].y + 1 + rand() % (phong[r].h - 2);

        vatPham[i].x      = px * TILE + TILE / 2;
        vatPham[i].y      = py * TILE + TILE / 2;
        vatPham[i].loai   = (i < SO_CHIA_KHOA_CAN) ? CHIA_KHOA : CO_VAT;
        vatPham[i].conLai = 1;
    }
}

void spawnBay() {
    int i;
    for (i = 0; i < MAX_BAY; i++) {
        int r  = 1 + rand() % (soPhong - 1);
        int px = phong[r].x + 1 + rand() % (phong[r].w - 2);
        int py = phong[r].y + 1 + rand() % (phong[r].h - 2);

        bay[i].x        = px * TILE + TILE / 2;
        bay[i].y        = py * TILE + TILE / 2;
        bay[i].hoatDong = 1;
    }
}

/* ============================================================
   CAP NHAT CAMERA, VA CHAM, FOG
   ============================================================ */
void capNhatCamera() {
    camX = nguoiX - (VIEW_W * TILE) / 2.0f;
    camY = nguoiY - (VIEW_H * TILE) / 2.0f;

    if (camX < 0)                      camX = 0;
    if (camY < 0)                      camY = 0;
    if (camX > MAP*TILE - VIEW_W*TILE) camX = MAP*TILE - VIEW_W*TILE;
    if (camY > MAP*TILE - VIEW_H*TILE) camY = MAP*TILE - VIEW_H*TILE;
}

int hopLe(float x, float y) {
    int trai = (int)(x - 14) / TILE;
    int phai = (int)(x + 14) / TILE;
    int tren = (int)(y - 14) / TILE;
    int duoi = (int)(y + 14) / TILE;

    if (trai < 0 || phai >= MAP || tren < 0 || duoi >= MAP) return 0;
    if (mapData[tren][trai]) return 0;
    if (mapData[tren][phai]) return 0;
    if (mapData[duoi][trai]) return 0;
    if (mapData[duoi][phai]) return 0;
    return 1;
}

void capNhatFog() {
    int cx = (int)(nguoiX / TILE);
    int cy = (int)(nguoiY / TILE);
    int dx, dy;

    for (dy = -4; dy <= 4; dy++)
        for (dx = -4; dx <= 4; dx++) {
            int nx = cx + dx, ny = cy + dy;
            if (nx >= 0 && ny >= 0 && nx < MAP && ny < MAP)
                daMo[ny][nx] = 1;
        }
}

/* ============================================================
   VE BAN DO (tile texture + fog of war)
   ============================================================ */
void veMap() {
    int startX = (int)(camX / TILE);
    int startY = (int)(camY / TILE);
    int i, j;

    for (i = 0; i <= VIEW_H; i++) {
        for (j = 0; j <= VIEW_W; j++) {
            int mx = startX + j;
            int my = startY + i;
            if (mx >= MAP || my >= MAP) continue;

            int sx = j * TILE - (int)camX % TILE;
            int sy = i * TILE - (int)camY % TILE;

            if (!daMo[my][mx]) {
                /* Vung chua kham pha */
                setfillstyle(SOLID_FILL, BLACK);
                bar(sx, sy, sx + TILE, sy + TILE);
                continue;
            }

            if (mapData[my][mx] == 1) {
                /* TUONG: SOLID mau xam + gia lap kiet gach */
                setfillstyle(SOLID_FILL, DARKGRAY);
                bar(sx, sy, sx + TILE, sy + TILE);

                setcolor(8);
                line(sx,          sy + TILE/2,  sx + TILE, sy + TILE/2);
                line(sx + TILE/2, sy,            sx + TILE/2, sy + TILE/2);
                line(sx,          sy + TILE*3/4, sx + TILE/2, sy + TILE*3/4);

                setcolor(BLACK);
                rectangle(sx, sy, sx + TILE, sy + TILE);
            } else {
                /* SAN: HATCH_FILL mau den nhat */
                setfillstyle(SOLID_FILL, 0);
                bar(sx, sy, sx + TILE, sy + TILE);

                setcolor(DARKGRAY);
                putpixel(sx + 8,        sy + 8,        DARKGRAY);
                putpixel(sx + TILE - 8, sy + 8,        DARKGRAY);
                putpixel(sx + 8,        sy + TILE - 8, DARKGRAY);
                putpixel(sx + TILE - 8, sy + TILE - 8, DARKGRAY);
            }
        }
    }
}

/* ============================================================
   VE NHAN VAT NGUOI THAM HIEM
   Dung: arc (mu), circle (mat), ellipse (dau/than),
         rectangle (ba lo), line (tay/chan/giay)
   ============================================================ */
void veNguoi() {
    if (batTuTimer > 0 && (batTuTimer / 5) % 2 == 1) return;

    int sx = (int)(nguoiX - camX);
    int sy = (int)(nguoiY - camY);

    /* Ba lo: rectangle mau nau phia sau than */
    setfillstyle(SOLID_FILL, 6);
    setcolor(DARKGRAY);
    bar(sx + 6, sy - 4, sx + 13, sy + 8);
    rectangle(sx + 6, sy - 4, sx + 13, sy + 8);
    setcolor(WHITE);
    line(sx + 6, sy + 2, sx + 13, sy + 2);   /* day ba lo */

    /* Than nguoi: ellipse xanh luc */
    setfillstyle(SOLID_FILL, CYAN);
    setcolor(CYAN);
    fillellipse(sx, sy + 3, 9, 12);

    /* Tay phai: line */
    setcolor(WHITE);
    line(sx + 9, sy - 1, sx + 14, sy + 5);

    /* Tay trai: line */
    line(sx - 9, sy - 1, sx - 14, sy + 5);

    /* Dau: ellipse trang */
    setfillstyle(SOLID_FILL, WHITE);
    setcolor(DARKGRAY);
    fillellipse(sx, sy - 9, 7, 7);

    /* Mu tham hiem: vanh mu (rectangle) + dinh mu (fillellipse) + vien (arc) */
    setfillstyle(SOLID_FILL, 6);
    setcolor(6);
    bar(sx - 10, sy - 15, sx + 10, sy - 13);  /* vanh mu rong */
    fillellipse(sx, sy - 19, 7, 5);            /* dinh mu tron */
    setcolor(DARKGRAY);
    arc(sx, sy - 14, 0, 180, 8);              /* duong cong vien mu */

    /* Bong mu: line trang nho */
    setcolor(WHITE);
    line(sx - 2, sy - 21, sx - 2, sy - 17);

    /* Mat: 2 fillellipse den */
    setfillstyle(SOLID_FILL, BLACK);
    fillellipse(sx - 3, sy - 9, 2, 2);
    fillellipse(sx + 3, sy - 9, 2, 2);

    /* Miem cuoi: arc mau hong */
    setcolor(RED);
    arc(sx, sy - 7, 200, 340, 3);

    /* Chan: 2 line */
    setcolor(CYAN);
    line(sx - 4, sy + 14, sx - 4, sy + 22);
    line(sx + 4, sy + 14, sx + 4, sy + 22);

    /* Giay: line ngang + arc mui giay */
    setcolor(DARKGRAY);
    line(sx - 7, sy + 22, sx - 1, sy + 22);
    line(sx + 1, sy + 22, sx + 7, sy + 22);
    arc(sx - 4, sy + 22, 180, 360, 3);
    arc(sx + 4, sy + 22, 180, 360, 3);
}

/* ============================================================
   VE CHIA KHOA
   Dung: fillellipse (vong), rectangle (cuong), line (rang),
         circle (hao quang)
   ============================================================ */
void veChiaKhoa(int sx, int sy) {
    /* Hao quang sang: circle mau vang nhat */
    setcolor(11);
    circle(sx, sy, 14);

    /* Vong khoa: fillellipse vang */
    setfillstyle(SOLID_FILL, YELLOW);
    setcolor(YELLOW);
    fillellipse(sx, sy - 6, 6, 6);

    /* Lo vong khoa: fillellipse den trong */
    setfillstyle(SOLID_FILL, BLACK);
    fillellipse(sx, sy - 6, 2, 2);

    /* Cuong khoa: rectangle vang */
    setfillstyle(SOLID_FILL, YELLOW);
    setcolor(YELLOW);
    bar(sx - 2, sy, sx + 2, sy + 11);

    /* Rang khoa: 2 duong line ngang */
    line(sx + 2, sy + 4,  sx + 6, sy + 4);
    line(sx + 2, sy + 8,  sx + 5, sy + 8);
}

/* ============================================================
   VE CO VAT (KIM CUONG)
   Dung: fillpoly (than), line (tia/chi tiet), arc (vien)
   ============================================================ */
void veCovat(int sx, int sy) {
    /* Than kim cuong: fillpoly 4 dinh */
    int pts[10] = {
        sx,      sy - 12,
        sx + 10, sy,
        sx,      sy + 12,
        sx - 10, sy,
        sx,      sy - 12
    };
    setfillstyle(SOLID_FILL, MAGENTA);
    fillpoly(4, pts);

    /* Chi tiet ben trong: line tao chieu sau */
    setcolor(WHITE);
    line(sx, sy - 12, sx + 10, sy);
    line(sx, sy - 12, sx - 10, sy);
    line(sx, sy,      sx,      sy + 12);

    /* Vien ngoai: drawpoly mau hong sang */
    setcolor(13);
    drawpoly(5, pts);

    /* Tia sang: 4 line tu goc */
    setcolor(YELLOW);
    line(sx,      sy - 14, sx,      sy - 19);
    line(sx,      sy + 14, sx,      sy + 19);
    line(sx - 12, sy,      sx - 17, sy);
    line(sx + 12, sy,      sx + 17, sy);

    /* Tia cheo nho */
    line(sx + 8,  sy - 8,  sx + 12, sy - 12);
    line(sx - 8,  sy - 8,  sx - 12, sy - 12);
}

/* ============================================================
   VE BAY GAI
   Dung: bar (nen), line (gai 8 huong), fillellipse (trung tam),
         rectangle (vien canh bao), arc (chi tiet)
   ============================================================ */
void veBay(int sx, int sy) {
    /* Nen bay: hinh vuong mau xam toi */
    setfillstyle(SOLID_FILL, DARKGRAY);
    setcolor(DARKGRAY);
    bar(sx - 12, sy - 12, sx + 12, sy + 12);

    /* 8 gai: line tu ban kinh 6 ra 13 */
    setcolor(RED);
    int a;
    for (a = 0; a < 360; a += 45) {
        double rad = a * 3.14159265 / 180.0;
        line(sx + (int)(6  * cos(rad)), sy + (int)(6  * sin(rad)),
             sx + (int)(13 * cos(rad)), sy + (int)(13 * sin(rad)));
    }

    /* Vong trung tam: fillellipse do */
    setfillstyle(SOLID_FILL, RED);
    setcolor(RED);
    fillellipse(sx, sy, 5, 5);

    /* Diem sang: fillellipse trang nho */
    setfillstyle(SOLID_FILL, WHITE);
    fillellipse(sx, sy, 2, 2);

    /* Vien canh bao: rectangle vang */
    setcolor(YELLOW);
    rectangle(sx - 12, sy - 12, sx + 12, sy + 12);

    /* Arc trang tri tai 4 goc vien */
    setcolor(YELLOW);
    arc(sx - 12, sy - 12, 270, 360, 4);
    arc(sx + 12, sy - 12, 180, 270, 4);
}

/* ============================================================
   VE VAT PHAM & BAY TREN BAN DO
   ============================================================ */
void veVatPham() {
    int i;
    for (i = 0; i < MAX_VAT_PHAM; i++) {
        if (!vatPham[i].conLai) continue;

        int sx = (int)(vatPham[i].x - camX);
        int sy = (int)(vatPham[i].y - camY);
        if (sx < -20 || sx > WIN_W + 20 || sy < -20 || sy > HUD_Y + 20) continue;

        if (vatPham[i].loai == CHIA_KHOA)
            veChiaKhoa(sx, sy);
        else
            veCovat(sx, sy);
    }
}

void veTatCaBay() {
    int i;
    for (i = 0; i < MAX_BAY; i++) {
        if (!bay[i].hoatDong) continue;

        int sx = (int)(bay[i].x - camX);
        int sy = (int)(bay[i].y - camY);
        if (sx < -20 || sx > WIN_W + 20 || sy < -20 || sy > HUD_Y + 20) continue;

        veBay(sx, sy);
    }
}

/* ============================================================
   VE CUA THOAT
   Dung: bar (than cua), arc (vom cua), circle (tay cam),
         rectangle (khung), outtextxy (nhan EXIT/LOCK)
   ============================================================ */
void veCua() {
    int sx = (int)(cuaX - camX);
    int sy = (int)(cuaY - camY);

    if (cuaMo) {
        /* Hao quang xanh: 2 circle lon */
        setcolor(10);
        circle(sx, sy, 24);
        circle(sx, sy, 22);

        /* 2 cot doc: bar xanh */
        setfillstyle(SOLID_FILL, GREEN);
        setcolor(GREEN);
        bar(sx - 17, sy - 22, sx - 10, sy + 20);
        bar(sx + 10,  sy - 22, sx + 17, sy + 20);

        /* Canh cua: bar xanh nhat */
        setfillstyle(SOLID_FILL, 10);
        bar(sx - 9, sy - 20, sx + 9, sy + 20);

        /* Vom cua: arc */
        setcolor(GREEN);
        arc(sx, sy - 20, 0, 180, 9);

        /* Hoa tiet ngang trong cua */
        setcolor(2);
        line(sx - 7, sy - 6, sx + 7, sy - 6);
        line(sx - 7, sy + 4, sx + 7, sy + 4);

        /* Tay cam: circle vang */
        setfillstyle(SOLID_FILL, YELLOW);
        setcolor(YELLOW);
        fillellipse(sx + 6, sy + 10, 3, 3);

        /* Nhan EXIT */
        settextstyle(DEFAULT_FONT, HORIZ_DIR, 1);
        setcolor(BLACK);
        outtextxy(sx - 10, sy + 24, "EXIT");

    } else {
        /* Cua KHOA: xam */
        setfillstyle(SOLID_FILL, DARKGRAY);
        setcolor(DARKGRAY);
        bar(sx - 17, sy - 22, sx + 17, sy + 20);

        /* Vom cua: arc */
        setcolor(8);
        arc(sx, sy - 22, 0, 180, 17);

        /* O khoa: fillellipse + bar */
        setfillstyle(SOLID_FILL, YELLOW);
        setcolor(YELLOW);
        fillellipse(sx, sy - 2, 6, 6);

        setfillstyle(SOLID_FILL, 6);
        bar(sx - 4, sy + 4, sx + 4, sy + 13);


        /* Lo vong khoa */
        setfillstyle(SOLID_FILL, DARKGRAY);
        fillellipse(sx, sy - 2, 2, 2);

        /* Vien ngoai vang */
        setcolor(YELLOW);
        rectangle(sx - 17, sy - 22, sx + 17, sy + 20);

        /* Nhan LOCK */
        settextstyle(DEFAULT_FONT, HORIZ_DIR, 1);
        setcolor(YELLOW);
        outtextxy(sx - 12, sy + 24, "LOCK");
    }
}

/* ============================================================
   VE TRAI TIM (cho HUD mang song)
   Dung: 2 arc tren + fillpoly than
   ============================================================ */
void veTraiTim(int cx, int cy, int r, int mau) {
    setcolor(mau);
    setfillstyle(SOLID_FILL, mau);

    /* 2 cung tron tao phan tren trai tim */
    arc(cx - r/2, cy - r/3, 0, 180, r/2);
    arc(cx + r/2, cy - r/3, 0, 180, r/2);

    /* Phan than: polygon hinh thang */
    int pts[8] = {
        cx - r,   cy - r/3,
        cx,       cy + r,
        cx + r,   cy - r/3,
        cx,       cy - r*2/3
    };
    fillpoly(4, pts);
}

/* ============================================================
   THANH HUD
   Dung: bar, rectangle, arc, fillellipse, settextstyle,
         setfillstyle, outtextxy
   ============================================================ */
void veHUD() {
    char buf[200];
    int  i;

    /* Nen HUD: 2 lop gradient */
    setfillstyle(SOLID_FILL, 1);
    bar(0, HUD_Y, WIN_W, WIN_H);
    setfillstyle(SOLID_FILL, BLUE);
    bar(0, HUD_Y + 2, WIN_W, WIN_H);

    /* Duong vien kep */
    setcolor(CYAN);
    line(0, HUD_Y,     WIN_W, HUD_Y);
    setcolor(WHITE);
    line(0, HUD_Y + 1, WIN_W, HUD_Y + 1);

    /* MANG SONG: chu HP + trai tim */
    settextstyle(DEFAULT_FONT, HORIZ_DIR, 1);
    setcolor(WHITE);
    outtextxy(8, HUD_Y + 10, "HP:");

    for (i = 0; i < mangMax; i++)
        veTraiTim(43 + i * 22, HUD_Y + 16, 7, (i < mang) ? RED : DARKGRAY);

    /* CHIA KHOA: bieu tuong nho + so */
    setfillstyle(SOLID_FILL, YELLOW);
    setcolor(YELLOW);
    fillellipse(110, HUD_Y + 11, 4, 4);   /* vong */
    bar(108, HUD_Y + 15, 112, HUD_Y + 23); /* cuong */
    line(112, HUD_Y + 17, 115, HUD_Y + 17);

    setcolor(YELLOW);
    sprintf(buf, "%d/%d", chiakhoaDaCoSlot, SO_CHIA_KHOA_CAN);
    outtextxy(120, HUD_Y + 10, buf);

    /* CO VAT: bieu tuong kim cuong + so */
    int dpx = 165, dpy = HUD_Y + 16;
    int dpts[10] = {
        dpx,     dpy - 8,
        dpx + 7, dpy,
        dpx,     dpy + 8,
        dpx - 7, dpy,
        dpx,     dpy - 8
    };
    setfillstyle(SOLID_FILL, MAGENTA);
    fillpoly(4, dpts);
    setcolor(MAGENTA);
    sprintf(buf, "x%d", covatDaCo);
    outtextxy(175, HUD_Y + 10, buf);

    /* DIEM */
    setcolor(WHITE);
    sprintf(buf, "Diem:%d", diem);
    outtextxy(218, HUD_Y + 10, buf);

    /* MAN */
    setcolor(CYAN);
    sprintf(buf, "Man:%d", manChoi);
    outtextxy(320, HUD_Y + 10, buf);

    /* TRANG THAI CUA */
    if (!cuaMo) {
        setcolor(YELLOW);
        sprintf(buf, "Can du %d chia khoa!", SO_CHIA_KHOA_CAN);
        outtextxy(390, HUD_Y + 10, buf);
    } else {
        setcolor(GREEN);
        outtextxy(390, HUD_Y + 10, "Cua mo! Tim EXIT xanh!");
    }
}

/* ============================================================
   LOGIC: THU THAP VAT PHAM + KIEM TRA BAY
   ============================================================ */
void thuThap() {
    int i;
    for (i = 0; i < MAX_VAT_PHAM; i++) {
        if (!vatPham[i].conLai) continue;

        float dx = nguoiX - vatPham[i].x;
        float dy = nguoiY - vatPham[i].y;

        if (dx*dx + dy*dy < 22.0f * 22.0f) {
            vatPham[i].conLai = 0;
            if (vatPham[i].loai == CHIA_KHOA) {
                chiakhoaDaCoSlot++;
                diem += 50;
                if (chiakhoaDaCoSlot >= SO_CHIA_KHOA_CAN) cuaMo = 1;
            } else {
                covatDaCo++;
                diem += 100;
            }
        }
    }
}

void kiemTraBay() {
    int i;
    if (batTuTimer > 0) return;

    for (i = 0; i < MAX_BAY; i++) {
        if (!bay[i].hoatDong) continue;

        float dx = nguoiX - bay[i].x;
        float dy = nguoiY - bay[i].y;

        if (dx*dx + dy*dy < 18.0f * 18.0f) {
            mang--;
            batTuTimer      = 120;
            bay[i].hoatDong = 0;
            break;
        }
    }
}

/* ============================================================
   MAN HINH CHAO / TITLE SCREEN
   Dung day du: settextstyle nhieu size, setfillstyle,
   arc, ellipse, rectangle, line, outtextxy
   ============================================================ */
void manHinhChao() {
    cleardevice();

    /* Nen: to tung dong de gia lap gradient */
    int yy;
    for (yy = 0; yy < WIN_H; yy++) {
        setcolor((yy < WIN_H / 2) ? 1 : 0);
        line(0, yy, WIN_W, yy);
    }

    /* Khung trang tri: rectangle doi */
    setcolor(CYAN);
    rectangle(12, 12, WIN_W - 12, WIN_H - 12);
    setcolor(WHITE);
    rectangle(16, 16, WIN_W - 16, WIN_H - 16);

    /* Arc goc trang tri */
    setcolor(YELLOW);
    arc(22,        22,        180, 270, 12);
    arc(WIN_W - 22, 22,       270, 360, 12);
    arc(22,        WIN_H - 22, 90,  180, 12);
    arc(WIN_W - 22, WIN_H - 22, 0,   90,  12);

    /* TEN GAME: 2 dong font khac nhau */
    settextstyle(DEFAULT_FONT, HORIZ_DIR, 3);
    setcolor(YELLOW);
    outtextxy(60, 30, "NHA THAM HIEM");

    settextstyle(DEFAULT_FONT, HORIZ_DIR, 2);
    setcolor(CYAN);
    outtextxy(110, 70, "VUNG DAT BI AN");

    /* Duong ke phan cach */
    setcolor(CYAN);
    line(28, 105, WIN_W - 28, 105);
    line(28, 107, WIN_W - 28, 107);

    /* Ve nhan vat mau o goc phai tiêu de */
    /* Mu */
    setfillstyle(SOLID_FILL, 6);
    bar(578, 28, 624, 32);
    fillellipse(601, 23, 12, 8);
    /* Dau */
    setfillstyle(SOLID_FILL, WHITE); setcolor(DARKGRAY);
    fillellipse(601, 44, 8, 8);
    /* Mat */
    setfillstyle(SOLID_FILL, BLACK);
    fillellipse(597, 43, 2, 2); fillellipse(605, 43, 2, 2);
    /* Than */
    setfillstyle(SOLID_FILL, CYAN); setcolor(CYAN);
    fillellipse(601, 62, 10, 13);
    /* Ba lo */
    setfillstyle(SOLID_FILL, 6); setcolor(DARKGRAY);
    bar(610, 51, 618, 64);
    /* Chan */
    setcolor(CYAN);
    line(596, 74, 596, 82); line(606, 74, 606, 82);
    setcolor(DARKGRAY);
    line(592, 82, 600, 82); line(602, 82, 610, 82);

    /* HUONG DAN co 2 cot */
    settextstyle(DEFAULT_FONT, HORIZ_DIR, 1);

    /* Cot trai */
    setcolor(YELLOW);
    outtextxy(35, 118, "DIEU KHIEN:");
    setcolor(WHITE);
    outtextxy(35, 138, "W / Mui len    : Di len");
    outtextxy(35, 156, "S / Mui xuong  : Di xuong");
    outtextxy(35, 174, "A / Mui trai   : Di trai");
    outtextxy(35, 192, "D / Mui phai   : Di phai");
    outtextxy(35, 210, "ESC            : Thoat");

    /* Cot phai: vat the */
    setcolor(YELLOW);
    outtextxy(340, 118, "VAT THE:");

    veChiaKhoa(355, 143);
    setcolor(WHITE);
    outtextxy(374, 136, ": Chia khoa (+50 diem)");

    veCovat(355, 176);
    setcolor(WHITE);
    outtextxy(374, 169, ": Co vat (+100 diem)");

    veBay(355, 210);
    setcolor(WHITE);
    outtextxy(374, 203, ": Bay gai (-1 mang)");

    /* Duong ke giua */
    setcolor(CYAN);
    line(28, 234, WIN_W - 28, 234);

    /* MUC TIEU */
    setcolor(YELLOW);
    outtextxy(35, 248, "MUC TIEU:");
    setcolor(WHITE);
    char buf[200];
    sprintf(buf, "1. Thu du %d chia khoa de mo cua thoat (EXIT xanh).", SO_CHIA_KHOA_CAN);
    outtextxy(35, 268, buf);
    outtextxy(35, 286, "2. Thu thap co vat kim cuong tim tang diem.");
    outtextxy(35, 304, "3. Tranh bay gai - mat 1 mang neu cham.");
    outtextxy(35, 322, "4. Ban do bi che (Fog of War) - kham pha de lo ra!");

    /* Hop phim bat dau */
    setfillstyle(SOLID_FILL, 1);
    bar(148, 410, WIN_W - 148, 448);
    setcolor(GREEN);
    rectangle(148, 410, WIN_W - 148, 448);

    settextstyle(DEFAULT_FONT, HORIZ_DIR, 2);
    setcolor(GREEN);
    outtextxy(158, 417, "Nhan phim bat ky de bat dau!");

    getch();
}

/* ============================================================
   MAN HINH GAME OVER
   ============================================================ */
void manHinhGameOver(int page) {
    setactivepage(page);
    cleardevice();

    setfillstyle(SOLID_FILL, BLACK);
    bar(0, 0, WIN_W, WIN_H);

    /* Khung doi mau do */
    setcolor(RED);
    rectangle(78, 78,  WIN_W - 78, WIN_H - 78);
    rectangle(83, 83,  WIN_W - 83, WIN_H - 83);

    /* Arc goc */
    setcolor(RED);
    arc(88,        88,        180, 270, 12);
    arc(WIN_W - 88, 88,       270, 360, 12);
    arc(88,        WIN_H - 88, 90,  180, 12);
    arc(WIN_W - 88, WIN_H - 88, 0,   90,  12);

    /* Tiêu de */
    settextstyle(DEFAULT_FONT, HORIZ_DIR, 4);
    setcolor(RED);
    outtextxy(145, 108, "GAME OVER");

    setcolor(RED);
    line(95, 165, WIN_W - 95, 165);

    settextstyle(DEFAULT_FONT, HORIZ_DIR, 1);
    setcolor(WHITE);

    char s[150];
    sprintf(s, "Kham pha den Man: %d", manChoi);
    outtextxy(185, 185, s);
    sprintf(s, "Tong diem: %d", diem);
    outtextxy(235, 215, s);
    sprintf(s, "Chia khoa da lay: %d", chiakhoaDaCoSlot);
    outtextxy(200, 245, s);
    sprintf(s, "Co vat da lay:    %d", covatDaCo);
    outtextxy(200, 270, s);

    /* Trai tim xam (het mang) */
    int hi;
    for (hi = 0; hi < mangMax; hi++)
        veTraiTim(228 + hi * 28, 318, 9, DARKGRAY);

    setcolor(GREEN);
    settextstyle(DEFAULT_FONT, HORIZ_DIR, 1);
    outtextxy(178, 358, "SPACE - Choi lai tu dau");
    setcolor(DARKGRAY);
    outtextxy(198, 383, "ESC   - Thoat game");

    setvisualpage(page);
}

/* ============================================================
   MAN HINH THANG MAN
   ============================================================ */
void manHinhThangMan(int page) {
    setactivepage(page);
    cleardevice();

    setfillstyle(SOLID_FILL, 0);
    bar(0, 0, WIN_W, WIN_H);

    /* Khung xanh la */
    setcolor(GREEN);
    rectangle(78, 78,  WIN_W - 78, WIN_H - 78);
    rectangle(82, 82,  WIN_W - 82, WIN_H - 82);

    /* Arc goc vang */
    setcolor(YELLOW);
    arc(88,        88,        180, 270, 14);
    arc(WIN_W - 88, 88,       270, 360, 14);
    arc(88,        WIN_H - 88, 90,  180, 14);
    arc(WIN_W - 88, WIN_H - 88, 0,   90,  14);

    /* Ngoi sao trung tam (line + fillellipse) */
    setcolor(YELLOW);
    int si;
    for (si = 0; si < 8; si++) {
        double rad = si * 3.14159 / 4.0;
        line(320 + (int)(14 * cos(rad)), 112 + (int)(14 * sin(rad)),
             320 + (int)(28 * cos(rad)), 112 + (int)(28 * sin(rad)));
    }
    setfillstyle(SOLID_FILL, YELLOW);
    fillellipse(320, 112, 11, 11);
    setfillstyle(SOLID_FILL, WHITE);
    fillellipse(320, 112, 4, 4);

    /* Tiêu de */
    settextstyle(DEFAULT_FONT, HORIZ_DIR, 3);
    setcolor(YELLOW);
    outtextxy(178, 132, "CHUC MUNG!");

    setcolor(GREEN);
    line(95, 182, WIN_W - 95, 182);

    settextstyle(DEFAULT_FONT, HORIZ_DIR, 1);
    setcolor(WHITE);

    char s[150];
    sprintf(s, "Hoan thanh Man %d thanh cong!", manChoi);
    outtextxy(178, 200, s);
    sprintf(s, "Diem hien tai: %d", diem);
    outtextxy(220, 230, s);
    sprintf(s, "Co vat da co: %d", covatDaCo);
    outtextxy(228, 260, s);

    setcolor(YELLOW);
    outtextxy(188, 300, "Thuong hoan thanh: +500 diem!");

    setcolor(GREEN);
    outtextxy(152, 360, "SPACE - Vao Man tiep theo");
    setcolor(DARKGRAY);
    outtextxy(192, 385, "ESC   - Thoat game");

    setvisualpage(page);
}

/* ============================================================
   HAM MAIN - VONG LAP GAME CHINH
   ============================================================ */
int main() {
    srand((unsigned)time(NULL));
    initwindow(WIN_W, WIN_H, "Nha Tham Hiem Vung Dat Bi An");

    manHinhChao();

    /* Khoi tao bien game */
    mang    = 3; mangMax = 3;
    diem    = 0; manChoi = 1;
    chiakhoaDaCoSlot = 0;
    covatDaCo        = 0;
    batTuTimer       = 0;

    taoMap();
    spawnVatPham();
    spawnBay();

    int page     = 0;
    int gameOver = 0;
    int thangMan = 0;

    /* ===== VONG LAP CHINH (double-buffering) ===== */
    while (1) {
        clock_t frameStart = clock();

        /* --- MAN HINH GAME OVER --- */
        if (gameOver) {
            manHinhGameOver(page);
            page = 1 - page;

            if (GetAsyncKeyState(VK_SPACE) & 0x8000) {
                Sleep(200);
                mang = 3; diem = 0; manChoi = 1;
                chiakhoaDaCoSlot = 0; covatDaCo = 0; batTuTimer = 0;
                taoMap(); spawnVatPham(); spawnBay();
                gameOver = 0;
            }
            if (GetAsyncKeyState(VK_ESCAPE) & 0x8000) break;
            while (clock() - frameStart < 16);
            continue;
        }

        /* --- MAN HINH THANG MAN --- */
        if (thangMan) {
            manHinhThangMan(page);
            page = 1 - page;

            if (GetAsyncKeyState(VK_SPACE) & 0x8000) {
                Sleep(200);
                manChoi++;
                chiakhoaDaCoSlot = 0; covatDaCo = 0; batTuTimer = 0;
                taoMap(); spawnVatPham(); spawnBay();
                thangMan = 0;
            }
            if (GetAsyncKeyState(VK_ESCAPE) & 0x8000) break;
            while (clock() - frameStart < 16);
            continue;
        }

        /* --- XU LY PHIM DIEU KHIEN --- */
        float newX = nguoiX, newY = nguoiY;

        if ((GetAsyncKeyState(VK_UP)    | GetAsyncKeyState('W')) & 0x8000) newY -= tocdo;
        if ((GetAsyncKeyState(VK_DOWN)  | GetAsyncKeyState('S')) & 0x8000) newY += tocdo;
        if ((GetAsyncKeyState(VK_LEFT)  | GetAsyncKeyState('A')) & 0x8000) newX -= tocdo;
        if ((GetAsyncKeyState(VK_RIGHT) | GetAsyncKeyState('D')) & 0x8000) newX += tocdo;

        /* Va cham doc lap 2 truc (truot doc tuong) */
        if (hopLe(newX, nguoiY)) nguoiX = newX;
        if (hopLe(nguoiX, newY)) nguoiY = newY;

        /* --- CAP NHAT LOGIC --- */
        capNhatCamera();
        capNhatFog();
        thuThap();
        kiemTraBay();
        if (batTuTimer > 0) batTuTimer--;

        /* --- VE KHUNG HINH --- */
        setactivepage(page);
        cleardevice();

        veMap();
        veTatCaBay();
        veVatPham();
        veCua();
        veNguoi();
        veHUD();

        setvisualpage(page);
        page = 1 - page;

        /* --- KIEM TRA DIEU KIEN THANG / THUA --- */

        /* Vao cua thoat khi da mo */
        if (cuaMo) {
            float dx = nguoiX - cuaX;
            float dy = nguoiY - cuaY;
            if (dx*dx + dy*dy < 20.0f * 20.0f) {
                diem    += 500 + manChoi * 100;
                thangMan = 1;
                Sleep(200);
            }
        }

        /* Het mang -> game over */
        if (mang <= 0) {
            gameOver = 1;
            Sleep(200);
        }

        /* ESC thoat */
        if (GetAsyncKeyState(VK_ESCAPE) & 0x8000) break;

        /* Giu ~60 FPS */
        while (clock() - frameStart < 16);
    }

    closegraph();
    return 0;
}

