/* QUAN LY CHUYEN DU LICH BANG CAY BST - GIAO DIEN WIN32 
gcc CSN_QuocBao_CayNhiPan.c -o dulich.exe -lgdi32 -mwindows */
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#define MAX_CODE 20
#define MAX_NAME 100
#define MAX_PLACE 100
#define MAX_TIME 50
#define DATA_FILE "chuyen_du_lich.dat"

/* ================== PHAN 1: CAU TRUC DU LIEU ================== */
typedef struct {
    char maChuyen[MAX_CODE];
    char tenChuyen[MAX_NAME];
    char diaDiem[MAX_PLACE];
    char thoiGian[MAX_TIME];
    double giaTour;
    int soLuongKhach;
} ChuyenDuLich;

typedef struct Node {
    ChuyenDuLich data;
    struct Node *left;
    struct Node *right;
} Node;

static Node *root = NULL;

/* ================== PHAN 2: CAC PHEP TOAN TREN BST ================== */
Node *searchNode(Node *p, const char *ma)
{
    int cmp;
    if (p == NULL) return NULL;
    cmp = strcmp(ma, p->data.maChuyen);
    if (cmp == 0) return p;
    return searchNode(cmp < 0 ? p->left : p->right, ma);
}

Node *insertNode(Node *p, const ChuyenDuLich *x, int *inserted)
{
    int cmp;
    if (p == NULL) {
        Node *q = (Node *)malloc(sizeof(Node));
        if (q == NULL) return NULL;
        q->data = *x;
        q->left = q->right = NULL;
        *inserted = 1;
        return q;
    }
    cmp = strcmp(x->maChuyen, p->data.maChuyen);
    if (cmp < 0) p->left = insertNode(p->left, x, inserted);
    else if (cmp > 0) p->right = insertNode(p->right, x, inserted);
    return p;
}

/* Tach nut nho nhat ra khoi cay con */
Node *detachMin(Node *p, Node **minNode)
{
    if (p->left == NULL) {
        *minNode = p;
        return p->right;
    }
    p->left = detachMin(p->left, minNode);
    return p;
}

Node *deleteNode(Node *p, const char *ma, int *deleted)
{
    int cmp;
    Node *temp = NULL;
    if (p == NULL) return NULL;
    cmp = strcmp(ma, p->data.maChuyen);
    if (cmp < 0) p->left = deleteNode(p->left, ma, deleted);
    else if (cmp > 0) p->right = deleteNode(p->right, ma, deleted);
    else {
        *deleted = 1;
        if (p->left == NULL || p->right == NULL) {   /* 0 hoac 1 con */
            temp = (p->left != NULL) ? p->left : p->right;
            free(p);
            return temp;
        }
        p->right = detachMin(p->right, &temp);       /* 2 con */
        p->data = temp->data;
        free(temp);
    }
    return p;
}

int countNodes(Node *p)
{
    return p == NULL ? 0 : 1 + countNodes(p->left) + countNodes(p->right);
}

int height(Node *p)
{
    int l, r;
    if (p == NULL) return 0;
    l = height(p->left);
    r = height(p->right);
    return 1 + (l > r ? l : r);
}

void freeTree(Node *p)
{
    if (p == NULL) return;
    freeTree(p->left);
    freeTree(p->right);
    free(p);
}

/* order: 0 = Inorder, 1 = Preorder, 2 = Postorder */
void traverse(Node *p, int order, Node **seq, int *n)
{
    if (p == NULL) return;
    if (order == 1) seq[(*n)++] = p;
    traverse(p->left, order, seq, n);
    if (order == 0) seq[(*n)++] = p;
    traverse(p->right, order, seq, n);
    if (order == 2) seq[(*n)++] = p;
}

/* ================== PHAN 3: LUU VA DOC TEP ================== */
int writeNode(Node *p, FILE *f)
{
    if (p == NULL) return 1;
    if (fwrite(&p->data, sizeof(ChuyenDuLich), 1, f) != 1) return 0;
    return writeNode(p->left, f) && writeNode(p->right, f);
}

void writeText(Node *p, FILE *f)
{
    if (p == NULL) return;
    writeText(p->left, f);
    fprintf(f, "%s | %s | %s | %s | %.0f | %d\n",
            p->data.maChuyen, p->data.tenChuyen, p->data.diaDiem,
            p->data.thoiGian, p->data.giaTour, p->data.soLuongKhach);
    writeText(p->right, f);
}

void exportText(void)
{
    FILE *f = fopen("danh_sach.txt", "w");
    if (f == NULL) return;
    writeText(root, f);
    fclose(f);
}
int saveToFile(void)
{
    int ok;
    FILE *f = fopen(DATA_FILE, "wb");
    if (f == NULL) return 0;
    ok = writeNode(root, f);      /* Preorder de giu hinh dang cay */
    if (fclose(f) != 0) ok = 0;
    exportText();
    return ok;
}

void loadFromFile(void)
{
    ChuyenDuLich x;
    int inserted;
    FILE *f = fopen(DATA_FILE, "rb");
    if (f == NULL) return;
    while (fread(&x, sizeof(x), 1, f) == 1)
        root = insertNode(root, &x, &inserted);
    fclose(f);
}

/* ================== PHAN 4: GIAO DIEN ================== */
enum { ID_ADD = 101, ID_FIND, ID_DEL, ID_UPDATE, ID_NEW, ID_CLEAR,
       ID_IN, ID_PRE, ID_POST, ID_LIST };

static HWND hMain, hEdit[6], hStatus, hOrderText, hList, hCanvas;
static char selected[MAX_CODE] = "";   /* ma chuyen dang chon */
static int orderMode = 0;
static int scrollX = 0, scrollY = 0;

#define COL_W 110
#define ROW_H 75
#define BOX_W 100
#define BOX_H 34

void setStatus(const char *s) { SetWindowTextA(hStatus, s); }

void warn(const char *s)
{
    MessageBoxA(hMain, s, "Thong bao", MB_OK | MB_ICONWARNING);
}

int confirm(const char *s)
{
    return MessageBoxA(hMain, s, "Xac nhan",
                       MB_YESNO | MB_ICONQUESTION) == IDYES;
}

void fillForm(const ChuyenDuLich *x)
{
    char buf[64];
    SetWindowTextA(hEdit[0], x->maChuyen);
    SetWindowTextA(hEdit[1], x->tenChuyen);
    SetWindowTextA(hEdit[2], x->diaDiem);
    SetWindowTextA(hEdit[3], x->thoiGian);
    sprintf(buf, "%.0f", x->giaTour);
    SetWindowTextA(hEdit[4], buf);
    sprintf(buf, "%d", x->soLuongKhach);
    SetWindowTextA(hEdit[5], buf);
}

void clearForm(void)
{
    int i;
    for (i = 0; i < 6; i++) SetWindowTextA(hEdit[i], "");
    selected[0] = '\0';
    SetFocus(hEdit[0]);
}

int readCode(char *ma)
{
    GetWindowTextA(hEdit[0], ma, MAX_CODE);
    if (ma[0] == '\0') {
        warn("Vui long nhap ma chuyen.");
        return 0;
    }
    return 1;
}

int onlySpaces(const char *s)
{
    while (isspace((unsigned char)*s)) s++;
    return *s == '\0';
}

int readForm(ChuyenDuLich *x)
{
    char buf[64], *end;
    long khach;

    memset(x, 0, sizeof(*x));
    if (!readCode(x->maChuyen)) return 0;
    GetWindowTextA(hEdit[1], x->tenChuyen, MAX_NAME);
    GetWindowTextA(hEdit[2], x->diaDiem, MAX_PLACE);
    GetWindowTextA(hEdit[3], x->thoiGian, MAX_TIME);

    GetWindowTextA(hEdit[4], buf, sizeof(buf));
    if (strchr(buf, '.') != NULL) {
    warn("Gia tour khong duoc dung dau cham.");
    return 0;
	}
    x->giaTour = strtod(buf, &end);
    if (end == buf || !onlySpaces(end) || !(x->giaTour >= 0)) {
        warn("Gia tour phai la so >= 0 (khong dung dau cham, phay ngan cach).");
        return 0;
    }

    GetWindowTextA(hEdit[5], buf, sizeof(buf));
    khach = strtol(buf, &end, 10);
    if (end == buf || !onlySpaces(end) || khach < 0) {
        warn("So khach phai la so nguyen >= 0.");
        return 0;
    }
    x->soLuongKhach = (int)khach;
    return 1;
}

/* Cap nhat danh sach, thu tu duyet va ve lai cay */
void refreshView(void)
{
    static const char *names[] = { "Inorder (LNR)", "Preorder (NLR)",
                                   "Postorder (LRN)" };
    int total = countNodes(root), n = 0, i;
    Node **seq = (Node **)malloc((total + 1) * sizeof(Node *));
    char *text = (char *)malloc(total * (MAX_CODE + 4) + 128);
    char line[400], *t;

    if (seq == NULL || text == NULL) {
        free(seq);
        free(text);
        return;
    }

    traverse(root, orderMode, seq, &n);
    t = text + sprintf(text, "%s - %d chuyen: ", names[orderMode], total);
    for (i = 0; i < n; i++)
        t += sprintf(t, "%s%s", i ? " -> " : "", seq[i]->data.maChuyen);
    SetWindowTextA(hOrderText, text);

    /* Danh sach luon hien theo Inorder (ma tang dan) */
    n = 0;
    traverse(root, 0, seq, &n);
    SendMessageA(hList, LB_RESETCONTENT, 0, 0);
    for (i = 0; i < n; i++) {
        ChuyenDuLich *d = &seq[i]->data;
        sprintf(line, "%-12.12s %-28.28s %-20.20s %-16.16s %14.0f %6d",
                d->maChuyen, d->tenChuyen, d->diaDiem, d->thoiGian,
                d->giaTour, d->soLuongKhach);
        SendMessageA(hList, LB_ADDSTRING, 0, (LPARAM)line);
    }

    free(seq);
    free(text);
    InvalidateRect(hCanvas, NULL, TRUE);
}

void saveAndRefresh(const char *msg)
{
    if (saveToFile()) setStatus(msg);
    else warn("Khong luu duoc du lieu vao tep.");
    refreshView();
}

/* ================== PHAN 5: THEM, TIM, XOA, CAP NHAT ================== */
void addTrip(void)
{
    ChuyenDuLich x;
    int inserted = 0;

    if (!readForm(&x)) return;
    if (searchNode(root, x.maChuyen) != NULL) {
        warn("Ma chuyen da ton tai.");
        return;
    }
    root = insertNode(root, &x, &inserted);
    if (!inserted) {
        warn("Khong du bo nho.");
        return;
    }
    strcpy(selected, x.maChuyen);
    saveAndRefresh("Them chuyen du lich thanh cong.");
}

void findTrip(void)
{
    char ma[MAX_CODE], path[600] = "Duong tim: ";
    Node *p = root;
    int cmp = 1;

    if (!readCode(ma)) return;

    /* Di tu goc, ghi lai duong di de minh hoa BST */
    while (p != NULL) {
        if (strlen(path) < sizeof(path) - 40) {
            strcat(path, p->data.maChuyen);
            strcat(path, "  ");
        }
        cmp = strcmp(ma, p->data.maChuyen);
        if (cmp == 0) break;
        p = cmp < 0 ? p->left : p->right;
    }

    if (p == NULL) {
        selected[0] = '\0';
        warn("Khong tim thay chuyen du lich.");
    } else {
        strcpy(selected, ma);
        fillForm(&p->data);
        setStatus(path);
    }
    InvalidateRect(hCanvas, NULL, TRUE);
}

void removeTrip(void)
{
    char ma[MAX_CODE], msg[100];
    int deleted = 0;

    if (!readCode(ma)) return;
    if (searchNode(root, ma) == NULL) {
        warn("Khong tim thay ma chuyen can xoa.");
        return;
    }
    sprintf(msg, "Xoa chuyen %s?", ma);
    if (!confirm(msg)) return;

    root = deleteNode(root, ma, &deleted);
    clearForm();
    saveAndRefresh("Xoa chuyen du lich thanh cong.");
}

/* Chon chuyen (Tim hoac bam vao cay), sua thong tin roi bam Cap nhat */
void updateTrip(void)
{
    ChuyenDuLich x;
    char oldCode[MAX_CODE], msg[120];
    int deleted = 0, inserted = 0;
    Node *p;

    if (!readForm(&x)) return;
    strcpy(oldCode, selected[0] ? selected : x.maChuyen);
    p = searchNode(root, oldCode);
    if (p == NULL) {
        warn("Khong tim thay chuyen can cap nhat.");
        return;
    }
    if (strcmp(oldCode, x.maChuyen) != 0 &&
        searchNode(root, x.maChuyen) != NULL) {
        warn("Ma chuyen moi da ton tai. Hay bam Tim truoc khi sua chuyen do.");
        return;
    }
    sprintf(msg, "Cap nhat chuyen %s?", oldCode);
    if (!confirm(msg)) return;

    if (strcmp(oldCode, x.maChuyen) == 0) {
        p->data = x;                       /* khoa khong doi */
    } else {
        /* Doi ma: them nut moi truoc, thanh cong moi xoa nut cu */
        root = insertNode(root, &x, &inserted);
        if (!inserted) {
            warn("Khong du bo nho.");
            return;
        }
        root = deleteNode(root, oldCode, &deleted);
    }
    strcpy(selected, x.maChuyen);
    saveAndRefresh("Cap nhat thanh cong.");
}

void clearAll(void)
{
    if (root == NULL) {
        warn("Cay dang rong.");
        return;
    }
    if (!confirm("Xoa toan bo du lieu?")) return;
    freeTree(root);
    root = NULL;
    clearForm();
    saveAndRefresh("Da xoa toan bo du lieu.");
}

/* ================== PHAN 6: VE CAY ================== */
/* Hoanh do lay theo thu tu Inorder nen cac nut khong de len nhau */
int nodeX(Node *p, Node **in, int n)
{
    int i;
    for (i = 0; i < n; i++)
        if (in[i] == p) return i * COL_W + COL_W / 2 + 10 - scrollX;
    return 0;
}

void drawNode(HDC hdc, Node *p, int depth, Node **in, Node **seq, int n)
{
    int x, y, i, order = 0;
    char label[64];
    HBRUSH brush, oldBrush;
    RECT r;
    Node *child[2];

    if (p == NULL) return;
    x = nodeX(p, in, n);
    y = depth * ROW_H + 15 - scrollY;
    child[0] = p->left;
    child[1] = p->right;

    for (i = 0; i < 2; i++) {
        if (child[i] == NULL) continue;
        MoveToEx(hdc, x, y + BOX_H, NULL);
        LineTo(hdc, nodeX(child[i], in, n), y + ROW_H);
        drawNode(hdc, child[i], depth + 1, in, seq, n);
    }

    for (i = 0; i < n; i++)
        if (seq[i] == p) order = i + 1;

    brush = CreateSolidBrush(strcmp(selected, p->data.maChuyen) == 0
                             ? RGB(255, 200, 0) : RGB(0, 170, 255));
    oldBrush = (HBRUSH)SelectObject(hdc, brush);
    RoundRect(hdc, x - BOX_W / 2, y, x + BOX_W / 2, y + BOX_H, 18, 18);
    SelectObject(hdc, oldBrush);
    DeleteObject(brush);

    SetRect(&r, x - BOX_W / 2 + 4, y, x + BOX_W / 2 - 4, y + BOX_H);
    DrawTextA(hdc, p->data.maChuyen, -1, &r,
              DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);

    sprintf(label, "(%d)", order);    /* thu tu duyet */
    TextOutA(hdc, x + 6, y + BOX_H + 1, label, (int)strlen(label));
}

/* Tim nut tai vi tri bam chuot */
Node *hitTest(Node *p, int depth, Node **in, int n, int mx, int my)
{
    int x, y;
    Node *q;
    if (p == NULL) return NULL;
    x = nodeX(p, in, n);
    y = depth * ROW_H + 15 - scrollY;
    if (abs(mx - x) <= BOX_W / 2 && my >= y && my <= y + BOX_H) return p;
    q = hitTest(p->left, depth + 1, in, n, mx, my);
    return q ? q : hitTest(p->right, depth + 1, in, n, mx, my);
}

void updateScroll(HWND hwnd)
{
    SCROLLINFO si;
    RECT rc;
    int size[2], page[2], *pos[2], bar;

    GetClientRect(hwnd, &rc);
    size[0] = countNodes(root) * COL_W + 20;
    size[1] = height(root) * ROW_H + 30;
    page[0] = rc.right;
    page[1] = rc.bottom;
    pos[0] = &scrollX;
    pos[1] = &scrollY;

    for (bar = 0; bar < 2; bar++) {
        if (*pos[bar] > size[bar] - page[bar]) *pos[bar] = size[bar] - page[bar];
        if (*pos[bar] < 0) *pos[bar] = 0;
        memset(&si, 0, sizeof(si));
        si.cbSize = sizeof(si);
        si.fMask = SIF_RANGE | SIF_PAGE | SIF_POS;
        si.nMax = size[bar] - 1;
        si.nPage = page[bar];
        si.nPos = *pos[bar];
        SetScrollInfo(hwnd, bar == 0 ? SB_HORZ : SB_VERT, &si, TRUE);
    }
}

LRESULT CALLBACK CanvasProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
{
    PAINTSTRUCT ps;
    HDC hdc;
    Node **in, **seq, *p;
    int total, n, m, *pos, code;

    switch (msg) {
    case WM_PAINT:
    case WM_LBUTTONDOWN:
        total = countNodes(root);
        in = (Node **)malloc((total + 1) * sizeof(Node *));
        seq = (Node **)malloc((total + 1) * sizeof(Node *));
        n = m = 0;
        if (in != NULL && seq != NULL) {
            traverse(root, 0, in, &n);
            traverse(root, orderMode, seq, &m);
        }
        if (msg == WM_PAINT) {
            updateScroll(hwnd);
            hdc = BeginPaint(hwnd, &ps);
            SetBkMode(hdc, TRANSPARENT);
            SelectObject(hdc, GetStockObject(DEFAULT_GUI_FONT));
            if (root == NULL) TextOutA(hdc, 10, 10, "Cay dang rong", 13);
            else if (n == total) drawNode(hdc, root, 0, in, seq, n);
            EndPaint(hwnd, &ps);
        } else {
            p = hitTest(root, 0, in, n, (short)LOWORD(lp), (short)HIWORD(lp));
            if (p != NULL) {
                strcpy(selected, p->data.maChuyen);
                fillForm(&p->data);
                InvalidateRect(hwnd, NULL, TRUE);
            }
        }
        free(in);
        free(seq);
        return 0;

    case WM_HSCROLL:
    case WM_VSCROLL:
        pos = msg == WM_HSCROLL ? &scrollX : &scrollY;
        code = LOWORD(wp);
        if (code == SB_LINEUP) *pos -= 30;
        else if (code == SB_LINEDOWN) *pos += 30;
        else if (code == SB_PAGEUP) *pos -= 200;
        else if (code == SB_PAGEDOWN) *pos += 200;
        else if (code == SB_THUMBTRACK) *pos = HIWORD(wp);
        updateScroll(hwnd);
        InvalidateRect(hwnd, NULL, TRUE);
        return 0;

    case WM_SIZE:
        InvalidateRect(hwnd, NULL, TRUE);
        return 0;
    }
    return DefWindowProcA(hwnd, msg, wp, lp);
}

/* ================== PHAN 7: CUA SO CHINH ================== */
HWND makeControl(const char *cls, const char *text, DWORD style,
                 int x, int y, int w, int h, int id)
{
    HWND c = CreateWindowA(cls, text, WS_CHILD | WS_VISIBLE | style,
                           x, y, w, h, hMain, (HMENU)(INT_PTR)id, NULL, NULL);
    SendMessageA(c, WM_SETFONT,
                 (WPARAM)GetStockObject(DEFAULT_GUI_FONT), TRUE);
    return c;
}

void createControls(void)
{
    static const char *labels[] = { "Ma chuyen", "Ten chuyen", "Dia diem",
        "Thoi gian", "Gia tour (VND)", "So khach" };
    static const int limits[] = { MAX_CODE - 1, MAX_NAME - 1, MAX_PLACE - 1,
        MAX_TIME - 1, 15, 9 };
    static const char *buttons[] = { "Them", "Tim", "Xoa", "Cap nhat",
        "Nhap moi", "Xoa tat ca", "Inorder", "Preorder", "Postorder" };
    int i;

    for (i = 0; i < 6; i++) {
        int x = 15 + (i % 3) * 330, y = 12 + (i / 3) * 32;
        makeControl("STATIC", labels[i], 0, x, y + 4, 90, 20, 0);
        hEdit[i] = makeControl("EDIT", "",
            WS_BORDER | WS_TABSTOP | ES_AUTOHSCROLL, x + 95, y, 215, 24, 0);
        SendMessageA(hEdit[i], EM_SETLIMITTEXT, limits[i], 0);
    }
    for (i = 0; i < 9; i++)
        makeControl("BUTTON", buttons[i], WS_TABSTOP,
                    15 + i * 109, 80, 102, 28, ID_ADD + i);

    hStatus = makeControl("STATIC", "San sang.", 0, 15, 115, 975, 20, 0);
    hOrderText = makeControl("EDIT", "",
        WS_BORDER | ES_READONLY | ES_AUTOHSCROLL, 15, 138, 975, 24, 0);
    hList = makeControl("LISTBOX", "",
        WS_BORDER | WS_VSCROLL | WS_HSCROLL | LBS_NOTIFY,
        15, 170, 975, 130, ID_LIST);
    SendMessageA(hList, WM_SETFONT,
                 (WPARAM)GetStockObject(ANSI_FIXED_FONT), TRUE);
    SendMessageA(hList, LB_SETHORIZONTALEXTENT, 900, 0);
    hCanvas = makeControl("TreeCanvas", "",
        WS_BORDER | WS_HSCROLL | WS_VSCROLL, 15, 305, 975, 355, 0);
}

/* Chon mot dong trong danh sach */
void selectFromList(void)
{
    int i = (int)SendMessageA(hList, LB_GETCURSEL, 0, 0);
    int total = countNodes(root), n = 0;
    Node **in;

    if (i < 0 || i >= total) return;
    in = (Node **)malloc(total * sizeof(Node *));
    if (in == NULL) return;
    traverse(root, 0, in, &n);
    strcpy(selected, in[i]->data.maChuyen);
    fillForm(&in[i]->data);
    free(in);
    InvalidateRect(hCanvas, NULL, TRUE);
}

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
{
    RECT rc;
    int w, h;

    switch (msg) {
    case WM_CREATE:
        hMain = hwnd;
        createControls();
        refreshView();
        return 0;

    case WM_SIZE:
        GetClientRect(hwnd, &rc);
        w = rc.right - 30;
        h = rc.bottom - 320;
        if (w > 0 && h > 0) MoveWindow(hCanvas, 15, 305, w, h, TRUE);
        return 0;

    case WM_COMMAND:
        if (LOWORD(wp) == ID_LIST) {
            if (HIWORD(wp) == LBN_SELCHANGE) selectFromList();
            return 0;
        }
        if (HIWORD(wp) != BN_CLICKED) break;
        switch (LOWORD(wp)) {
        case ID_ADD:    addTrip(); break;
        case ID_FIND:   findTrip(); break;
        case ID_DEL:    removeTrip(); break;
        case ID_UPDATE: updateTrip(); break;
        case ID_NEW:
            clearForm();
            InvalidateRect(hCanvas, NULL, TRUE);
            break;
        case ID_CLEAR:  clearAll(); break;
        case ID_IN:
        case ID_PRE:
        case ID_POST:
            orderMode = LOWORD(wp) - ID_IN;
            refreshView();
            break;
        }
        return 0;

    case WM_DESTROY:
        freeTree(root);
        root = NULL;
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcA(hwnd, msg, wp, lp);
}

int WINAPI WinMain(HINSTANCE hInst, HINSTANCE hPrev, LPSTR cmd, int show)
{
    WNDCLASSA wc;
    HWND hwnd;
    MSG msg;

    (void)hPrev;
    (void)cmd;
    loadFromFile();

    memset(&wc, 0, sizeof(wc));
    wc.hInstance = hInst;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    wc.lpfnWndProc = CanvasProc;
    wc.lpszClassName = "TreeCanvas";
    RegisterClassA(&wc);
    wc.lpfnWndProc = WndProc;
    wc.lpszClassName = "TravelWindow";
    wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
    RegisterClassA(&wc);

    hwnd = CreateWindowA("TravelWindow", "Quan ly chuyen du lich - Cay BST",
        WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN,
        CW_USEDEFAULT, CW_USEDEFAULT, 1025, 720, NULL, NULL, hInst, NULL);
    if (hwnd == NULL) return 1;
    ShowWindow(hwnd, show);
    UpdateWindow(hwnd);

    while (GetMessageA(&msg, NULL, 0, 0)) {
        if (!IsDialogMessageA(hwnd, &msg)) {   /* phim Tab chuyen o nhap */
            TranslateMessage(&msg);
            DispatchMessageA(&msg);
        }
    }
    return (int)msg.wParam;
}
