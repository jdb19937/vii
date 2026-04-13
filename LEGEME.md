# VII — VI, melius

Editor textus fundamentalis in C puro, sine ullis dependentiis externis.

> **Nota:** README.md ignorandum est. Anglice scriptum est ad barbaros ineruditos pecunia emungendos.

## Aedificatio

```
face
```

Hoc `vii` aedificat.

## Usus

```
vii                    — aperi editorem vacuum
vii plica.txt          — aperi plicam
```

## Modi

| Modus | Descriptio |
|---|---|
| Normalis | modus mandatorum — defaltus |
| Inserendi | modus inserendi textum |
| Mandati | linea mandati (:) |
| Quaerendi | modus quaerendi (/) |

## Mandata — modus normalis

### Motus

| Clavis | Actio |
|---|---|
| `h` `j` `k` `l` | sinistram, deorsum, sursum, dextram |
| `w` `b` `e` | verbum proximum, praecedens, finis verbi |
| `0` `$` | principium, finis lineae |
| `gg` `G` | principium, finis plicae |
| `Ctrl-U` `Ctrl-D` | dimidium paginae sursum, deorsum |
| `PgUp` `PgDn` | pagina sursum, deorsum |

### Inserendi

| Clavis | Actio |
|---|---|
| `i` | insere ante cursorem |
| `a` | insere post cursorem |
| `I` | insere ad principium lineae |
| `A` | insere ad finem lineae |
| `o` | nova linea infra |
| `O` | nova linea supra |

### Deletio et mutatio

| Clavis | Actio |
|---|---|
| `x` | dele characterem sub cursore |
| `dd` | dele lineam |
| `r` | substitue characterem |
| `J` | coniunge lineam cum inferiore |
| `u` | restitue (undo) |

### Quaerens

| Clavis | Actio |
|---|---|
| `/` | quaere ante |
| `n` | inventum proximum |
| `N` | inventum praecedens |

## Mandata — linea mandati

| Mandatum | Actio |
|---|---|
| `:w` | salva |
| `:w nomen` | salva ut nomen |
| `:q` | exi |
| `:q!` | exi sine salvatione |
| `:wq` `:x` | salva et exi |
| `:NUM` | saltus ad lineam |

## Modus inserendi

Esc redit ad modum normalem. Backspace delet retro. Enter frangit lineam.

## Plicae

| Plica | Descriptio |
|---|---|
| `vii.c` | fons principalis |
| `vii.h` | caput publicum |
| `Faceplica` | aedificatio |

## Licentia

Liberum. Dominium publicum. Utere quomodo vis.
