/*
 * vii.h — VII editor caput
 *
 * Definitiones typorum, constantium, structurarum pro editore
 * vi fundamentali. VII = vi improved, vel septem.
 */

#ifndef VII_H
#define VII_H

#include <termios.h>

/* ================================================================
 * constantiae
 * ================================================================ */

#define VII_VERSIO      "0.1"
#define TABULAE_SPATIA  8
#define LINEA_STATUS    1
#define LINEA_MANDATI   1
#define QUAERE_MAX      256
#define MANDATUM_MAX    256
#define VIA_MAX_VII     4096

/* ================================================================
 * modi editoris
 * ================================================================ */

typedef enum {
    MODUS_NORMALIS = 0,     /* modus mandatorum */
    MODUS_INSERENDI,        /* modus inserendi textum */
    MODUS_MANDATI,          /* modus lineae mandati (:) */
    MODUS_QUAERENDI,        /* modus quaerendi (/) */
} modus_t;

/* ================================================================
 * linea editoris — una linea textus
 * ================================================================ */

typedef struct {
    char *characteres;      /* contentum lineae */
    int longitudo;          /* longitudo characterum */
} linea_t;

/* ================================================================
 * status editoris — status totius editoris
 * ================================================================ */

typedef struct {
    /* lineae textus */
    linea_t *lineae;
    int num_linearum;

    /* positus cursoris */
    int cx;                 /* columna cursoris in characteribus */
    int cy;                 /* linea cursoris */
    int rx;                 /* columna reddita (post tabulae) */

    /* scorrimentum (offset visionis) */
    int linea_offset;       /* prima linea visibilis */
    int columna_offset;     /* prima columna visibilis */

    /* dimensiones terminalis */
    int versus;             /* versus disponibiles */
    int columnae;           /* columnae disponibiles */

    /* modus */
    modus_t modus;

    /* plica */
    char *nomen_plicae;     /* nomen plicae apertae */
    int mutatum;            /* num mutatum sit post ultimam salvationem */

    /* alveus mandati / quaerendi */
    char alveus_mandati[MANDATUM_MAX];
    int longitudo_mandati;
    char alveus_quaerendi[QUAERE_MAX];
    int longitudo_quaerendi;

    /* nuntius status */
    char nuntius[256];

    /* terminalis originalis */
    struct termios termios_originalis;
} status_t;

/* ================================================================
 * functiones — terminalis
 * ================================================================ */

void vii_terminalis_crudus(status_t *s);
void vii_terminalis_restitue(status_t *s);
int  vii_terminalis_dimetire(int *versus, int *columnae);

/* ================================================================
 * functiones — redditio
 * ================================================================ */

void vii_redde(status_t *s);

/* ================================================================
 * functiones — motus cursoris
 * ================================================================ */

void vii_move(status_t *s, int clavis);

/* ================================================================
 * functiones — mandata
 * ================================================================ */

void vii_age_normalem(status_t *s, int clavis);
void vii_age_inserentem(status_t *s, int clavis);
void vii_age_mandatum(status_t *s, int clavis);
void vii_age_quaerentem(status_t *s, int clavis);

/* ================================================================
 * functiones — plica
 * ================================================================ */

int  vii_aperi(status_t *s, const char *via);
int  vii_salva(status_t *s);

/* ================================================================
 * functiones — lineae
 * ================================================================ */

void vii_linea_insere(status_t *s, int ad, const char *chorda, int lon);
void vii_linea_dele(status_t *s, int ad);
void vii_linea_insere_characterem(status_t *s, int c);
void vii_linea_dele_characterem(status_t *s);
void vii_linea_frange(status_t *s);
void vii_linea_coniunge(status_t *s);

/* ================================================================
 * functiones — quaerens
 * ================================================================ */

void vii_quaere(status_t *s);

/* ================================================================
 * functiones — initium et circuitus
 * ================================================================ */

void vii_initia(status_t *s);
void vii_circuitus(status_t *s);

#endif /* VII_H */
