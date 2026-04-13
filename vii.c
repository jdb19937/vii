/*
 * vii.c — VII editor
 *
 * Editor vi fundamentalis in C puro, sine ullis dependentiis externis.
 * VII = vi improved, vel septem.
 *
 * Modi: normalis, inserendi, mandati (:), quaerendi (/).
 * Mandata: h/j/k/l, i/a/o/O, x, dd, w/b/e/0/$,
 *          G/gg, :w, :q, :wq, :q!, /quaere, n/N, u.
 */

#include "vii.h"

#include <ctype.h>
#include <errno.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include <sys/ioctl.h>

/* ================================================================
 * claves speciales
 * ================================================================ */

enum {
    CLAVIS_NIHIL     = 0,
    CLAVIS_SURSUM    = 1000,
    CLAVIS_DEORSUM,
    CLAVIS_SINISTRAM,
    CLAVIS_DEXTRAM,
    CLAVIS_DOMUS,
    CLAVIS_FINIS,
    CLAVIS_PAGINA_SUR,
    CLAVIS_PAGINA_DEO,
    CLAVIS_DELE,
    CLAVIS_EFFUGIUM   = 27,
    CLAVIS_REVERTENS  = 13,
    CLAVIS_RETRORSUM  = 127,
};

/* ================================================================
 * undo — historia simplex
 * ================================================================ */

#define UNDO_MAX 512

typedef enum {
    UNDO_INSERE_CHAR,
    UNDO_DELE_CHAR,
    UNDO_INSERE_LINEAM,
    UNDO_DELE_LINEAM,
    UNDO_FRANGE_LINEAM,
    UNDO_CONIUNGE_LINEAM,
} undo_genus_t;

typedef struct {
    undo_genus_t genus;
    int cx, cy;
    int c;
    char *chorda;
    int longitudo;
} undo_t;

static undo_t undo_acervus[UNDO_MAX];
static int    undo_vertex = 0;

static void undo_pelle(
    undo_genus_t genus, int cx, int cy,
    int c, const char *chorda, int lon
) {
    if (undo_vertex >= UNDO_MAX) {
        /* libera antiquissimam */
        free(undo_acervus[0].chorda);
        memmove(
            &undo_acervus[0], &undo_acervus[1],
            (UNDO_MAX - 1) * sizeof(undo_t)
        );
        undo_vertex = UNDO_MAX - 1;
    }
    undo_t *u    = &undo_acervus[undo_vertex++];
    u->genus     = genus;
    u->cx        = cx;
    u->cy        = cy;
    u->c         = c;
    u->chorda    = NULL;
    u->longitudo = 0;
    if (chorda && lon > 0) {
        u->chorda = malloc(lon + 1);
        if (u->chorda) {
            memcpy(u->chorda, chorda, lon);
            u->chorda[lon] = '\0';
            u->longitudo   = lon;
        }
    }
}

/* ================================================================
 * alveus — alveus dynamicus pro redditione
 * ================================================================ */

typedef struct {
    char *data;
    int longitudo;
    int capacitas;
} alveus_t;

static void alveus_initia(alveus_t *a)
{
    a->data      = NULL;
    a->longitudo = 0;
    a->capacitas = 0;
}

static void alveus_adde(alveus_t *a, const char *s, int lon)
{
    if (a->longitudo + lon > a->capacitas) {
        int nova = a->capacitas ? a->capacitas * 2 : 1024;
        while (nova < a->longitudo + lon)
            nova *= 2;
        char *novum = realloc(a->data, nova);
        if (!novum)
            return;
        a->data      = novum;
        a->capacitas = nova;
    }
    memcpy(a->data + a->longitudo, s, lon);
    a->longitudo += lon;
}

static void alveus_libera(alveus_t *a)
{
    free(a->data);
    a->data      = NULL;
    a->longitudo = 0;
    a->capacitas = 0;
}

/* ================================================================
 * terminalis
 * ================================================================ */

static void morire(const char *nuntius)
{
    write(STDOUT_FILENO, "\x1b[2J", 4);
    write(STDOUT_FILENO, "\x1b[H", 3);
    perror(nuntius);
    exit(1);
}

void vii_terminalis_crudus(status_t *s)
{
    if (tcgetattr(STDIN_FILENO, &s->termios_originalis) == -1)
        morire("tcgetattr");

    struct termios crudus = s->termios_originalis;
    crudus.c_iflag &= ~(BRKINT | ICRNL | INPCK | ISTRIP | IXON);
    crudus.c_oflag &= ~(OPOST);
    crudus.c_cflag |= (CS8);
    crudus.c_lflag &= ~(ECHO | ICANON | IEXTEN | ISIG);
    crudus.c_cc[VMIN]  = 0;
    crudus.c_cc[VTIME] = 1;

    if (tcsetattr(STDIN_FILENO, TCSAFLUSH, &crudus) == -1)
        morire("tcsetattr");
}

void vii_terminalis_restitue(status_t *s)
{
    tcsetattr(STDIN_FILENO, TCSAFLUSH, &s->termios_originalis);
}

int vii_terminalis_dimetire(int *versus, int *columnae)
{
    struct winsize ws;
    if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &ws) == -1 || ws.ws_col == 0)
        return -1;
    *columnae = ws.ws_col;
    *versus   = ws.ws_row;
    return 0;
}

/* ================================================================
 * lectio clavis
 * ================================================================ */

static int lege_clavem(void)
{
    int nread;
    char c;
    while ((nread = read(STDIN_FILENO, &c, 1)) != 1) {
        if (nread == -1 && errno != EAGAIN)
            morire("read");
    }

    if (c == '\x1b') {
        char seq[3];
        if (read(STDIN_FILENO, &seq[0], 1) != 1)
            return CLAVIS_EFFUGIUM;
        if (read(STDIN_FILENO, &seq[1], 1) != 1)
            return CLAVIS_EFFUGIUM;

        if (seq[0] == '[') {
            if (seq[1] >= '0' && seq[1] <= '9') {
                if (read(STDIN_FILENO, &seq[2], 1) != 1)
                    return CLAVIS_EFFUGIUM;
                if (seq[2] == '~') {
                    switch (seq[1]) {
                    case '1': return CLAVIS_DOMUS;
                    case '3': return CLAVIS_DELE;
                    case '4': return CLAVIS_FINIS;
                    case '5': return CLAVIS_PAGINA_SUR;
                    case '6': return CLAVIS_PAGINA_DEO;
                    case '7': return CLAVIS_DOMUS;
                    case '8': return CLAVIS_FINIS;
                    }
                }
            } else {
                switch (seq[1]) {
                case 'A': return CLAVIS_SURSUM;
                case 'B': return CLAVIS_DEORSUM;
                case 'C': return CLAVIS_DEXTRAM;
                case 'D': return CLAVIS_SINISTRAM;
                case 'H': return CLAVIS_DOMUS;
                case 'F': return CLAVIS_FINIS;
                }
            }
        } else if (seq[0] == 'O') {
            switch (seq[1]) {
            case 'H': return CLAVIS_DOMUS;
            case 'F': return CLAVIS_FINIS;
            }
        }
        return CLAVIS_EFFUGIUM;
    }
    return (unsigned char)c;
}

/* ================================================================
 * lineae — operationes
 * ================================================================ */

void vii_linea_insere(status_t *s, int ad, const char *chorda, int lon)
{
    if (ad < 0 || ad > s->num_linearum)
        return;

    s->lineae = realloc(s->lineae, sizeof(linea_t) * (s->num_linearum + 1));
    if (!s->lineae)
        morire("realloc");

    memmove(
        &s->lineae[ad + 1], &s->lineae[ad],
        sizeof(linea_t) * (s->num_linearum - ad)
    );

    s->lineae[ad].longitudo   = lon;
    s->lineae[ad].characteres = malloc(lon + 1);
    if (!s->lineae[ad].characteres)
        morire("malloc");
    if (lon > 0)
        memcpy(s->lineae[ad].characteres, chorda, lon);
    s->lineae[ad].characteres[lon] = '\0';

    s->num_linearum++;
    s->mutatum = 1;
}

void vii_linea_dele(status_t *s, int ad)
{
    if (ad < 0 || ad >= s->num_linearum)
        return;

    undo_pelle(
        UNDO_DELE_LINEAM, 0, ad, 0,
        s->lineae[ad].characteres, s->lineae[ad].longitudo
    );

    free(s->lineae[ad].characteres);
    memmove(
        &s->lineae[ad], &s->lineae[ad + 1],
        sizeof(linea_t) * (s->num_linearum - ad - 1)
    );
    s->num_linearum--;
    s->mutatum = 1;
}

void vii_linea_insere_characterem(status_t *s, int c)
{
    if (s->cy >= s->num_linearum)
        vii_linea_insere(s, s->num_linearum, "", 0);

    linea_t *lin     = &s->lineae[s->cy];
    lin->characteres = realloc(lin->characteres, lin->longitudo + 2);
    if (!lin->characteres)
        morire("realloc");

    memmove(
        &lin->characteres[s->cx + 1], &lin->characteres[s->cx],
        lin->longitudo - s->cx + 1
    );
    lin->characteres[s->cx] = c;
    lin->longitudo++;
    s->cx++;
    s->mutatum = 1;

    undo_pelle(UNDO_INSERE_CHAR, s->cx - 1, s->cy, c, NULL, 0);
}

void vii_linea_dele_characterem(status_t *s)
{
    if (s->cy >= s->num_linearum)
        return;
    linea_t *lin = &s->lineae[s->cy];
    if (s->cx >= lin->longitudo)
        return;

    undo_pelle(
        UNDO_DELE_CHAR, s->cx, s->cy,
        lin->characteres[s->cx], NULL, 0
    );

    memmove(
        &lin->characteres[s->cx], &lin->characteres[s->cx + 1],
        lin->longitudo - s->cx
    );
    lin->longitudo--;
    s->mutatum = 1;
}

void vii_linea_frange(status_t *s)
{
    if (s->cy >= s->num_linearum)
        return;
    linea_t *lin = &s->lineae[s->cy];

    undo_pelle(UNDO_FRANGE_LINEAM, s->cx, s->cy, 0, NULL, 0);

    vii_linea_insere(
        s, s->cy + 1,
        &lin->characteres[s->cx],
        lin->longitudo - s->cx
    );

    /* trunca lineam currentem — re-acquire post realloc */
    lin = &s->lineae[s->cy];
    lin->longitudo = s->cx;
    lin->characteres[s->cx] = '\0';

    s->cy++;
    s->cx = 0;
}

void vii_linea_coniunge(status_t *s)
{
    if (s->cy <= 0)
        return;

    linea_t *supra = &s->lineae[s->cy - 1];
    linea_t *infra = &s->lineae[s->cy];
    int cx_novum   = supra->longitudo;

    undo_pelle(UNDO_CONIUNGE_LINEAM, cx_novum, s->cy - 1, 0, NULL, 0);

    supra->characteres = realloc(
        supra->characteres,
        supra->longitudo + infra->longitudo + 1
    );
    if (!supra->characteres)
        morire("realloc");
    memcpy(
        &supra->characteres[supra->longitudo],
        infra->characteres, infra->longitudo
    );
    supra->longitudo += infra->longitudo;
    supra->characteres[supra->longitudo] = '\0';

    /* infra delebitur — sed sine undo (iam supra notatum) */
    free(infra->characteres);
    memmove(
        &s->lineae[s->cy], &s->lineae[s->cy + 1],
        sizeof(linea_t) * (s->num_linearum - s->cy - 1)
    );
    s->num_linearum--;

    s->cy--;
    s->cx      = cx_novum;
    s->mutatum = 1;
}

/* ================================================================
 * plica — lectio et scriptio
 * ================================================================ */

int vii_aperi(status_t *s, const char *via)
{
    free(s->nomen_plicae);
    s->nomen_plicae = strdup(via);

    FILE *fp = fopen(via, "r");
    if (!fp)
        return -1;

    char *linea      = NULL;
    size_t capacitas = 0;
    ssize_t lon;

    while ((lon = getline(&linea, &capacitas, fp)) != -1) {
        while (lon > 0 && (linea[lon - 1] == '\n' || linea[lon - 1] == '\r'))
            lon--;
        vii_linea_insere(s, s->num_linearum, linea, lon);
    }
    free(linea);
    fclose(fp);
    s->mutatum = 0;
    return 0;
}

int vii_salva(status_t *s)
{
    if (!s->nomen_plicae)
        return -1;

    FILE *fp = fopen(s->nomen_plicae, "w");
    if (!fp)
        return -1;

    int octeti = 0;
    for (int i = 0; i < s->num_linearum; i++) {
        fwrite(s->lineae[i].characteres, 1, s->lineae[i].longitudo, fp);
        fwrite("\n", 1, 1, fp);
        octeti += s->lineae[i].longitudo + 1;
    }
    fclose(fp);
    s->mutatum = 0;

    snprintf(
        s->nuntius, sizeof(s->nuntius),
        "\"%s\" %dL, %dB scriptum",
        s->nomen_plicae, s->num_linearum, octeti
    );
    return 0;
}

/* ================================================================
 * scorrimentum
 * ================================================================ */

static void scorre(status_t *s)
{
    /* computa rx (columna reddita cum tabulis) */
    s->rx = 0;
    if (s->cy < s->num_linearum) {
        linea_t *lin = &s->lineae[s->cy];
        for (int i = 0; i < s->cx && i < lin->longitudo; i++) {
            if (lin->characteres[i] == '\t')
                s->rx += (TABULAE_SPATIA - 1) - (s->rx % TABULAE_SPATIA);
            s->rx++;
        }
    }

    if (s->cy < s->linea_offset)
        s->linea_offset = s->cy;
    if (s->cy >= s->linea_offset + s->versus)
        s->linea_offset = s->cy - s->versus + 1;
    if (s->rx < s->columna_offset)
        s->columna_offset = s->rx;
    if (s->rx >= s->columna_offset + s->columnae)
        s->columna_offset = s->rx - s->columnae + 1;
}

/* ================================================================
 * redditio
 * ================================================================ */

static void redde_lineas(status_t *s, alveus_t *ab)
{
    for (int y = 0; y < s->versus; y++) {
        int linea_plicae = y + s->linea_offset;
        if (linea_plicae >= s->num_linearum) {
            alveus_adde(ab, "~", 1);
        } else {
            linea_t *lin = &s->lineae[linea_plicae];
            /* redde cum tabulis expansis */
            int rx = 0;
            for (int i = 0; i < lin->longitudo; i++) {
                if (lin->characteres[i] == '\t') {
                    do {
                        if (
                            rx >= s->columna_offset &&
                            rx < s->columna_offset + s->columnae
                        )
                            alveus_adde(ab, " ", 1);
                        rx++;
                    } while (rx % TABULAE_SPATIA != 0);
                } else {
                    if (
                        rx >= s->columna_offset &&
                        rx < s->columna_offset + s->columnae
                    )
                        alveus_adde(ab, &lin->characteres[i], 1);
                    rx++;
                }
            }
        }
        /* purga residuum lineae */
        alveus_adde(ab, "\x1b[K", 3);
        alveus_adde(ab, "\r\n", 2);
    }
}

static void redde_statum(status_t *s, alveus_t *ab)
{
    /* linea status — inversa */
    alveus_adde(ab, "\x1b[7m", 4);

    char sinistrum[256];
    char dextrum[64];

    const char *nomen_modi;
    switch (s->modus) {
    case MODUS_INSERENDI: nomen_modi = "-- INSERE --"; break;
    case MODUS_MANDATI:   nomen_modi = ":";            break;
    case MODUS_QUAERENDI: nomen_modi = "/";            break;
    default:              nomen_modi = "";              break;
    }

    int lon_sin = snprintf(
        sinistrum, sizeof(sinistrum), " %.20s %s%s",
        s->nomen_plicae ? s->nomen_plicae : "[novum]",
        s->mutatum ? "[+] " : "",
        nomen_modi
    );
    int lon_dex = snprintf(
        dextrum, sizeof(dextrum), "%d/%d  %d:%d ",
        s->cy + 1, s->num_linearum,
        s->cy + 1, s->cx + 1
    );

    if (lon_sin > s->columnae)
        lon_sin = s->columnae;
    alveus_adde(ab, sinistrum, lon_sin);

    while (lon_sin < s->columnae) {
        if (s->columnae - lon_sin == lon_dex) {
            alveus_adde(ab, dextrum, lon_dex);
            break;
        }
        alveus_adde(ab, " ", 1);
        lon_sin++;
    }

    alveus_adde(ab, "\x1b[m", 3);
    alveus_adde(ab, "\r\n", 2);

    /* linea mandati / nuntii */
    alveus_adde(ab, "\x1b[K", 3);
    if (s->modus == MODUS_MANDATI) {
        alveus_adde(ab, ":", 1);
        alveus_adde(ab, s->alveus_mandati, s->longitudo_mandati);
    } else if (s->modus == MODUS_QUAERENDI) {
        alveus_adde(ab, "/", 1);
        alveus_adde(ab, s->alveus_quaerendi, s->longitudo_quaerendi);
    } else if (s->nuntius[0]) {
        alveus_adde(ab, s->nuntius, strlen(s->nuntius));
        s->nuntius[0] = '\0';
    }
}

void vii_redde(status_t *s)
{
    scorre(s);

    alveus_t ab;
    alveus_initia(&ab);

    /* occulta cursorem, move ad principium */
    alveus_adde(&ab, "\x1b[?25l", 6);
    alveus_adde(&ab, "\x1b[H", 3);

    redde_lineas(s, &ab);
    redde_statum(s, &ab);

    /* positus cursoris */
    char cursoris[32];
    int lon;
    if (s->modus == MODUS_MANDATI) {
        lon = snprintf(
            cursoris, sizeof(cursoris), "\x1b[%d;%dH",
            s->versus + 2, s->longitudo_mandati + 2
        );
    } else if (s->modus == MODUS_QUAERENDI) {
        lon = snprintf(
            cursoris, sizeof(cursoris), "\x1b[%d;%dH",
            s->versus + 2, s->longitudo_quaerendi + 2
        );
    } else {
        lon = snprintf(
            cursoris, sizeof(cursoris), "\x1b[%d;%dH",
            s->cy - s->linea_offset + 1,
            s->rx - s->columna_offset + 1
        );
    }
    alveus_adde(&ab, cursoris, lon);

    /* ostende cursorem */
    alveus_adde(&ab, "\x1b[?25h", 6);

    write(STDOUT_FILENO, ab.data, ab.longitudo);
    alveus_libera(&ab);
}

/* ================================================================
 * motus cursoris
 * ================================================================ */

void vii_move(status_t *s, int clavis)
{
    linea_t *lin = (s->cy < s->num_linearum) ? &s->lineae[s->cy] : NULL;

    switch (clavis) {
    case 'h': case CLAVIS_SINISTRAM:
        if (s->cx > 0)
            s->cx--;
        break;
    case 'l': case CLAVIS_DEXTRAM:
        if (lin && s->cx < lin->longitudo - 1)
            s->cx++;
        break;
    case 'j': case CLAVIS_DEORSUM:
        if (s->cy < s->num_linearum - 1)
            s->cy++;
        break;
    case 'k': case CLAVIS_SURSUM:
        if (s->cy > 0)
            s->cy--;
        break;
    case '0': case CLAVIS_DOMUS:
        s->cx = 0;
        break;
    case '$': case CLAVIS_FINIS:
        if (lin && lin->longitudo > 0)
            s->cx = lin->longitudo - 1;
        break;
    case 'w': /* verbum proximum */
        if (lin) {
            int i = s->cx;
            while (i < lin->longitudo && !isspace(lin->characteres[i]))
                i++;
            while (i < lin->longitudo && isspace(lin->characteres[i]))
                i++;
            if (i < lin->longitudo) {
                s->cx = i;
            } else if (s->cy < s->num_linearum - 1) {
                s->cy++;
                s->cx = 0;
            }
        }
        break;
    case 'b': /* verbum praecedens */
        if (lin) {
            int i = s->cx;
            if (i > 0)
                i--;
            while (i > 0 && isspace(lin->characteres[i]))
                i--;
            while (i > 0 && !isspace(lin->characteres[i - 1]))
                i--;
            s->cx = i;
        }
        break;
    case 'e': /* finis verbi */
        if (lin) {
            int i = s->cx;
            if (i < lin->longitudo - 1)
                i++;
            while (i < lin->longitudo - 1 && isspace(lin->characteres[i]))
                i++;
            while (i < lin->longitudo - 1 && !isspace(lin->characteres[i + 1]))
                i++;
            s->cx = i;
        }
        break;
    }

    /* constrine cx ad longitudinem lineae */
    lin       = (s->cy < s->num_linearum) ? &s->lineae[s->cy] : NULL;
    int maxcx = lin ? lin->longitudo - 1 : 0;
    if (maxcx < 0)
        maxcx = 0;
    if (s->cx > maxcx && s->modus == MODUS_NORMALIS)
        s->cx = maxcx;
}

/* ================================================================
 * quaerens
 * ================================================================ */

void vii_quaere(status_t *s)
{
    if (s->longitudo_quaerendi == 0)
        return;

    for (int i = 0; i < s->num_linearum; i++) {
        int idx        = (s->cy + i + 1) % s->num_linearum;
        linea_t *lin   = &s->lineae[idx];
        char *inventum = strstr(lin->characteres, s->alveus_quaerendi);
        if (inventum) {
            s->cy = idx;
            s->cx = inventum - lin->characteres;
            snprintf(
                s->nuntius, sizeof(s->nuntius),
                "/%s", s->alveus_quaerendi
            );
            return;
        }
    }
    snprintf(
        s->nuntius, sizeof(s->nuntius),
        "exemplar non inventum: %s", s->alveus_quaerendi
    );
}

static void quaere_retro(status_t *s)
{
    if (s->longitudo_quaerendi == 0)
        return;

    for (int i = 0; i < s->num_linearum; i++) {
        int idx        = (s->cy - i - 1 + s->num_linearum) % s->num_linearum;
        linea_t *lin   = &s->lineae[idx];
        char *inventum = strstr(lin->characteres, s->alveus_quaerendi);
        if (inventum) {
            s->cy = idx;
            s->cx = inventum - lin->characteres;
            return;
        }
    }
    snprintf(
        s->nuntius, sizeof(s->nuntius),
        "exemplar non inventum: %s", s->alveus_quaerendi
    );
}

/* ================================================================
 * undo
 * ================================================================ */

static void vii_undo(status_t *s)
{
    if (undo_vertex <= 0) {
        snprintf(s->nuntius, sizeof(s->nuntius), "nihil ad restituendum");
        return;
    }

    undo_t *u = &undo_acervus[--undo_vertex];

    switch (u->genus) {
    case UNDO_INSERE_CHAR:
        s->cy = u->cy;
        s->cx = u->cx;
        vii_linea_dele_characterem(s);
        undo_vertex--; /* dele_characterem pellit — tolle */
        break;
    case UNDO_DELE_CHAR:
        s->cy = u->cy;
        s->cx = u->cx;
        vii_linea_insere_characterem(s, u->c);
        s->cx = u->cx; /* restitue positum */
        undo_vertex--; /* insere_characterem pellit — tolle */
        break;
    case UNDO_INSERE_LINEAM:
        /* non implementatum simpliciter */
        break;
    case UNDO_DELE_LINEAM:
        vii_linea_insere(s, u->cy, u->chorda, u->longitudo);
        s->cy = u->cy;
        s->cx = 0;
        break;
    case UNDO_FRANGE_LINEAM:
        s->cy = u->cy + 1;
        s->cx = 0;
        vii_linea_coniunge(s);
        undo_vertex--; /* coniunge pellit — tolle */
        break;
    case UNDO_CONIUNGE_LINEAM:
        s->cy = u->cy;
        s->cx = u->cx;
        vii_linea_frange(s);
        undo_vertex--; /* frange pellit — tolle */
        s->cy = u->cy;
        s->cx = u->cx;
        break;
    }

    free(u->chorda);
    u->chorda  = NULL;
    s->mutatum = 1;
}

/* ================================================================
 * mandata — modus normalis
 * ================================================================ */

void vii_age_normalem(status_t *s, int clavis)
{
    switch (clavis) {
    /* motus */
    case 'h': case 'j': case 'k': case 'l':
    case '0': case '$': case 'w': case 'b': case 'e':
    case CLAVIS_SURSUM: case CLAVIS_DEORSUM:
    case CLAVIS_SINISTRAM: case CLAVIS_DEXTRAM:
    case CLAVIS_DOMUS: case CLAVIS_FINIS:
        vii_move(s, clavis);
        break;

    /* inserendi */
    case 'i':
        s->modus = MODUS_INSERENDI;
        break;
    case 'a':
        if (
            s->cy < s->num_linearum &&
            s->cx < s->lineae[s->cy].longitudo
        )
            s->cx++;
        s->modus = MODUS_INSERENDI;
        break;
    case 'A':
        if (s->cy < s->num_linearum)
            s->cx = s->lineae[s->cy].longitudo;
        s->modus = MODUS_INSERENDI;
        break;
    case 'o':
        if (s->cy < s->num_linearum)
            s->cx = s->lineae[s->cy].longitudo;
        vii_linea_frange(s);
        s->modus = MODUS_INSERENDI;
        break;
    case 'O':
        vii_linea_insere(s, s->cy, "", 0);
        s->cx    = 0;
        s->modus = MODUS_INSERENDI;
        break;
    case 'I':
        s->cx    = 0;
        s->modus = MODUS_INSERENDI;
        break;

    /* deletio */
    case 'x':
        vii_linea_dele_characterem(s);
        break;
    case 'd': {
            int c2 = lege_clavem();
            if (c2 == 'd') {
                vii_linea_dele(s, s->cy);
                if (s->cy >= s->num_linearum && s->cy > 0)
                    s->cy--;
                if (s->num_linearum == 0)
                    vii_linea_insere(s, 0, "", 0);
                s->cx = 0;
            }
            break;
        }

    /* substituendi */
    case 'r': {
            int c2 = lege_clavem();
            if (c2 >= 32 && c2 < 127 && s->cy < s->num_linearum) {
                linea_t *lin = &s->lineae[s->cy];
                if (s->cx < lin->longitudo) {
                    lin->characteres[s->cx] = c2;
                    s->mutatum = 1;
                }
            }
            break;
        }

    /* coniunctio */
    case 'J':
        if (s->cy < s->num_linearum - 1) {
            /* move ad lineam inferiorem et coniunge */
            s->cy++;
            vii_linea_coniunge(s);
        }
        break;

    /* navigatio */
    case 'G':
        s->cy = s->num_linearum - 1;
        s->cx = 0;
        break;
    case 'g': {
            int c2 = lege_clavem();
            if (c2 == 'g') {
                s->cy = 0;
                s->cx = 0;
            }
            break;
        }

    case CLAVIS_PAGINA_SUR:
        s->cy -= s->versus;
        if (s->cy < 0)
            s->cy = 0;
        break;
    case CLAVIS_PAGINA_DEO:
        s->cy += s->versus;
        if (s->cy >= s->num_linearum)
            s->cy = s->num_linearum - 1;
        if (s->cy < 0)
            s->cy = 0;
        break;

    /* Ctrl-U / Ctrl-D — dimidium paginae */
    case 21: /* Ctrl-U */
        s->cy -= s->versus / 2;
        if (s->cy < 0)
            s->cy = 0;
        break;
    case 4: /* Ctrl-D */
        s->cy += s->versus / 2;
        if (s->cy >= s->num_linearum)
            s->cy = s->num_linearum - 1;
        if (s->cy < 0)
            s->cy = 0;
        break;

    /* mandatum */
    case ':':
        s->modus = MODUS_MANDATI;
        s->longitudo_mandati = 0;
        s->alveus_mandati[0] = '\0';
        break;

    /* quaerens */
    case '/':
        s->modus = MODUS_QUAERENDI;
        s->longitudo_quaerendi = 0;
        s->alveus_quaerendi[0] = '\0';
        break;
    case 'n':
        vii_quaere(s);
        break;
    case 'N':
        quaere_retro(s);
        break;

    /* undo */
    case 'u':
        vii_undo(s);
        break;
    }
}

/* ================================================================
 * mandata — modus inserendi
 * ================================================================ */

void vii_age_inserentem(status_t *s, int clavis)
{
    switch (clavis) {
    case CLAVIS_EFFUGIUM:
        s->modus = MODUS_NORMALIS;
        if (s->cx > 0)
            s->cx--;
        break;
    case CLAVIS_REVERTENS:
        vii_linea_frange(s);
        break;
    case CLAVIS_RETRORSUM:
    case 8: /* Ctrl-H */
        if (s->cx > 0) {
            s->cx--;
            vii_linea_dele_characterem(s);
        } else if (s->cy > 0) {
            vii_linea_coniunge(s);
        }
        break;
    case CLAVIS_DELE:
        vii_linea_dele_characterem(s);
        break;
    case CLAVIS_SURSUM: case CLAVIS_DEORSUM:
    case CLAVIS_SINISTRAM: case CLAVIS_DEXTRAM:
        vii_move(s, clavis);
        break;
    default:
        if (clavis >= 32 && clavis < 127)
            vii_linea_insere_characterem(s, clavis);
        else if (clavis == '\t')
            vii_linea_insere_characterem(s, '\t');
        break;
    }
}

/* ================================================================
 * mandata — modus mandati (:)
 * ================================================================ */

static void exsequere_mandatum(status_t *s)
{
    char *m = s->alveus_mandati;

    if (strcmp(m, "q") == 0) {
        if (s->mutatum) {
            snprintf(
                s->nuntius, sizeof(s->nuntius),
                "mutationes non salvatae (adde ! ad cogendum)"
            );
            return;
        }
        vii_terminalis_restitue(s);
        write(STDOUT_FILENO, "\x1b[2J", 4);
        write(STDOUT_FILENO, "\x1b[H", 3);
        exit(0);
    }
    if (strcmp(m, "q!") == 0) {
        vii_terminalis_restitue(s);
        write(STDOUT_FILENO, "\x1b[2J", 4);
        write(STDOUT_FILENO, "\x1b[H", 3);
        exit(0);
    }
    if (strcmp(m, "w") == 0) {
        if (vii_salva(s) == -1)
            snprintf(s->nuntius, sizeof(s->nuntius), "error scribendi");
        return;
    }
    if (strcmp(m, "wq") == 0 || strcmp(m, "x") == 0) {
        vii_salva(s);
        vii_terminalis_restitue(s);
        write(STDOUT_FILENO, "\x1b[2J", 4);
        write(STDOUT_FILENO, "\x1b[H", 3);
        exit(0);
    }

    /* :w nomen_plicae */
    if (strncmp(m, "w ", 2) == 0) {
        free(s->nomen_plicae);
        s->nomen_plicae = strdup(m + 2);
        if (vii_salva(s) == -1)
            snprintf(s->nuntius, sizeof(s->nuntius), "error scribendi");
        return;
    }

    /* :NUM — saltus ad lineam */
    char *finis;
    long num = strtol(m, &finis, 10);
    if (*finis == '\0' && num > 0) {
        s->cy = (int)num - 1;
        if (s->cy >= s->num_linearum)
            s->cy = s->num_linearum - 1;
        s->cx = 0;
        return;
    }

    snprintf(
        s->nuntius, sizeof(s->nuntius),
        "mandatum ignotum: %s", m
    );
}

void vii_age_mandatum(status_t *s, int clavis)
{
    switch (clavis) {
    case CLAVIS_EFFUGIUM:
        s->modus = MODUS_NORMALIS;
        break;
    case CLAVIS_REVERTENS:
        s->alveus_mandati[s->longitudo_mandati] = '\0';
        exsequere_mandatum(s);
        s->modus = MODUS_NORMALIS;
        break;
    case CLAVIS_RETRORSUM:
    case 8:
        if (s->longitudo_mandati > 0)
            s->longitudo_mandati--;
        else
            s->modus = MODUS_NORMALIS;
        break;
    default:
        if (
            clavis >= 32 && clavis < 127 &&
            s->longitudo_mandati < MANDATUM_MAX - 1
        )
            s->alveus_mandati[s->longitudo_mandati++] = clavis;
        break;
    }
}

/* ================================================================
 * mandata — modus quaerendi (/)
 * ================================================================ */

void vii_age_quaerentem(status_t *s, int clavis)
{
    switch (clavis) {
    case CLAVIS_EFFUGIUM:
        s->modus = MODUS_NORMALIS;
        break;
    case CLAVIS_REVERTENS:
        s->alveus_quaerendi[s->longitudo_quaerendi] = '\0';
        vii_quaere(s);
        s->modus = MODUS_NORMALIS;
        break;
    case CLAVIS_RETRORSUM:
    case 8:
        if (s->longitudo_quaerendi > 0)
            s->longitudo_quaerendi--;
        else
            s->modus = MODUS_NORMALIS;
        break;
    default:
        if (
            clavis >= 32 && clavis < 127 &&
            s->longitudo_quaerendi < QUAERE_MAX - 1
        )
            s->alveus_quaerendi[s->longitudo_quaerendi++] = clavis;
        break;
    }
}

/* ================================================================
 * initium et circuitus principalis
 * ================================================================ */

void vii_initia(status_t *s)
{
    memset(s, 0, sizeof(status_t));

    if (vii_terminalis_dimetire(&s->versus, &s->columnae) == -1)
        morire("vii_terminalis_dimetire");

    s->versus -= LINEA_STATUS + LINEA_MANDATI;

    /* incipe cum una linea vacua */
    vii_linea_insere(s, 0, "", 0);
    s->mutatum = 0;
}

void vii_circuitus(status_t *s)
{
    for (;;) {
        vii_redde(s);
        int clavis = lege_clavem();

        switch (s->modus) {
        case MODUS_NORMALIS:  vii_age_normalem(s, clavis);   break;
        case MODUS_INSERENDI: vii_age_inserentem(s, clavis);  break;
        case MODUS_MANDATI:   vii_age_mandatum(s, clavis);    break;
        case MODUS_QUAERENDI: vii_age_quaerentem(s, clavis);  break;
        }
    }
}

/* ================================================================
 * principale
 * ================================================================ */

int main(int argc, char *argv[])
{
    status_t s;
    vii_initia(&s);
    vii_terminalis_crudus(&s);

    if (argc >= 2) {
        if (vii_aperi(&s, argv[1]) == -1)
            snprintf(
                s.nuntius, sizeof(s.nuntius),
                "plica nova: %s", argv[1]
            );
    }

    vii_circuitus(&s);

    vii_terminalis_restitue(&s);
    return 0;
}
