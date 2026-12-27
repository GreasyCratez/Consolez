"""bent_spec.py - Consolez BENT page (REV GC-147): roasted chestnut solder mask, vintage organ console in copper.

Q-Links in COLUMNS: Bank 1 = Sag, Ghost, Flutter, Clock; Bank 2 = Ring, Burn, Cap, Bend.
"""
import bent_board as bb

bb.MASKS.setdefault("chestnut", dict(sub=(44, 22, 12), pour=(106, 52, 28), hi=(132, 66, 36), hi2=(162, 86, 48),
                                     hatch=(142, 74, 42), panel=(30, 14, 8), line=(248, 240, 224),
                                     dim=(228, 206, 178), edge=(38, 18, 10), bevel=(126, 62, 34)))

_mascot_mask = bb.mascot_mask


def _organbench_mask(kind, x, y, s=1.0):
    """A vintage dual-manual console organ silhouette with vinyl disc crest etched in copper."""
    if kind != "organbench":
        return _mascot_mask(kind, x, y, s)
    from PIL import Image, ImageDraw
    m = Image.new("L", (bb.W * bb.K, bb.H * bb.K), 0)
    d = ImageDraw.Draw(m)
    extras, dots = [], []

    def T(px, py):
        return (x + px * s, y + py * s)

    def rect(x0, y0, x1, y1, fill=255):
        d.polygon(bb.pts([T(x0, y0), T(x1, y0), T(x1, y1), T(x0, y1)]), fill=fill)

    # Console body + side cheeks + legs
    rect(24, 52, 210, 142)
    rect(34, 142, 62, 228)
    rect(172, 142, 200, 228)
    # Key manuals knocked out
    rect(44, 82, 190, 100, 0)
    rect(44, 108, 190, 126, 0)
    # Vinyl disc resting on top of the console music desk
    bb._ell(d, *T(117, 36), 34 * s, 34 * s, 255)
    bb._ell(d, *T(117, 36), 9 * s, 9 * s, 0)
    # Gold drawbars & pedals
    for k in range(9):
        kx = 52 + k * 16
        extras.append(([T(kx, 60), T(kx, 74)], 1.6))
    for k in range(7):
        px = 76 + k * 13
        extras.append(([T(px, 214), T(px, 232)], 1.6))
    return m, extras, dots


bb.mascot_mask = _organbench_mask

COL_X = (40, 962)
ROW_Y = (44, 186, 328, 470)


def _slot_box(row, col):
    return COL_X[row], ROW_Y[col], bb.SLOT_W, bb.SLOT_H


def _qlink_rects():
    return ["%d %d %d %d" % (x - 6, ROW_Y[0] - 6, bb.SLOT_W + 12, ROW_Y[3] + bb.SLOT_H - ROW_Y[0] + 12) for x in COL_X]


bb.slot_box = _slot_box
bb.qlink_rects = _qlink_rects
bb.SLOT_X = list(COL_X)


def qlink_columns(spec):
    return [[c["param"] for c in spec["top"]], [c["param"] for c in spec["bottom"]]]


LPAD = bb.SLOT_W + 14
RPAD = -14


def lpad(k):
    return (COL_X[0] + LPAD, ROW_Y[k] + bb.SLOT_H + 14)


def rpad(k):
    return (COL_X[1] + RPAD, ROW_Y[k] - 14)


U1 = (470, 112)
U2 = (790, 112)
U3 = (790, 214)
RV1 = (430, 326)
RV2 = (430, 224)
BATT = (770, 462)
JMP = (690, 412)


def parts(d, lyr):
    _ = lyr
    bb.dip(d, U1[0], U1[1], 8, 120, 58, ["CONSOLE", "9 DRAWBAR"], print_size=14)
    bb.silk_text(d, (U1[0] - 94, U1[1] + 20), "U1", 14)
    bb.dip(d, U2[0], U2[1], 16, 150, 58, ["SHIMMER", "FDN CORE"], print_size=14)
    bb.silk_text(d, (U2[0] - 110, U2[1] + 20), "U2", 14)
    bb.dip(d, U3[0], U3[1], 8, 116, 58, ["RING MOD", "TUBE AMP"], print_size=14)
    bb.silk_text(d, (U3[0] - 92, U3[1] + 20), "U3", 14)
    bb.trimpot(d, RV1[0], RV1[1], 28, 35)
    bb.silk_text(d, (RV1[0] - 16, RV1[1] + 22), "RV1 SAG", 13)
    bb.trimpot(d, RV2[0], RV2[1], 26, 75)
    bb.silk_text(d, (RV2[0] - 16, RV2[1] + 22), "RV2 BURN", 13)
    bb.battery_9v(d, BATT[0], BATT[1], 150, 84)
    bb.silk_text(d, (BATT[0] + 40, BATT[1] - 22), "BT1  9V", 14, bold=True)
    for k in range(3):
        bb.silk_rect(d, (JMP[0] - 30 + k * 34 - 12, JMP[1] - 10, JMP[0] - 30 + k * 34 + 12, JMP[1] + 10), r=3)
    bb.silk_text(d, (JMP[0] - 40, JMP[1] + 16), "JP1 STOCK DARK GLASS", 12)


SPEC = dict(
    mask="chestnut",
    title="CONSOLEZ",
    rev="REV GC-147",
    mascot=("organbench", 530, 224, 0.72),
    seed=147,
    top=[
        dict(kind="knob", param="Sag", name="Sag", pad_dx=LPAD, to=(RV1[0] - 16, RV1[1]),
             path=bb.route_hv(lpad(0), (RV1[0] - 16, RV1[1]))),
        dict(kind="knob", param="Ghost", name="Ghost", pad_dx=LPAD, to=(U2[0] - 74, U2[1] + 20),
             path=bb.route_hv(lpad(1), (U2[0] - 74, U2[1] + 20))),
        dict(kind="knob", param="Flutter", name="Flutter", pad_dx=LPAD, to=(U1[0] - 58, U1[1] + 22),
             path=bb.route_hv(lpad(2), (U1[0] - 58, U1[1] + 22))),
        dict(kind="knob", param="Clock", name="Clock", pad_dx=LPAD, to=(U2[0] - 74, U2[1] - 10),
             path=bb.route_hv(lpad(3), (U2[0] - 74, U2[1] - 10))),
    ],
    bottom=[
        dict(kind="knob", param="Ring", name="Ring", pad_dx=RPAD, to=(U3[0] + 64, U3[1]),
             path=bb.route_hv(rpad(0), (U3[0] + 64, U3[1]))),
        dict(kind="knob", param="Burn", name="Burn", pad_dx=RPAD, to=(RV2[0] + 14, RV2[1]),
             path=bb.route_hv(rpad(1), (RV2[0] + 14, RV2[1]))),
        dict(kind="seg", param="Cap", name="Cap", options=["Stock", "Dark", "Glass"]),
        dict(kind="toggle", param="Bend", name="BEND"),
    ],
    traces=[
        [(U1[0] + 64, U1[1]), (U2[0] - 80, U2[1])],
        [(U2[0], U2[1] + 36), (U2[0], U3[1] - 36)],
        [(U1[0], U1[1] + 36), (U1[0], 260), (RV1[0], RV1[1] - 18)],
        [(BATT[0] + 70, BATT[1]), (BATT[0] + 70, 396), (RV1[0], 396), (RV1[0], RV1[1] + 18)],
    ],
    parts=parts,
    tape=[(508, 380, 68, 20, -6, 144)],
    wires=[
        ((U2[0] + 46, U2[1] + 30), (U2[0] + 82, U2[1] + 76), (U2[0] + 82, U2[1] + 10), (U2[0] + 56, U2[1] - 30), (240, 196, 56)),
    ],
    leads=[((U3[0] + 66, U3[1] + 28), (RV1[0] + 22, RV1[1] + 4), -20, 150, (220, 44, 44), 50)],
    glue=[(RV1[0] + 18, RV1[1] + 8, 18, 12)],
    kapton=[(JMP[0] + 6, JMP[1] - 28, 56, 14, 7, 21)],
    sticker=(886, 304),
    notes=[
        (388, 168, "sag the rails", 19, -3),
        (554, 164, "shimmer feedback", 19, 3),
        (370, 474, "hot transformer", 19, 4),
        (760, 366, "stray carrier", 19, 4),
        (560, 60, "prog console", 19, -3),
    ],
    arrows=[[(900, 560), (920, 552), (944, 540)]],
    skulls=[(1150, 120, 10)],
    stars=[(360, 250), (944, 500)],
    tag=(840, 395),
    legend=(360, 560),
)

PRODUCT = "Consolez"
TABS = ["PEDAL", "BENT"]
ACTIVE = 1
DEMO = {"Sag": (0.25, "25 %"), "Ghost": (0.50, "50 %"), "Flutter": (0.20, "20 %"), "Clock": (0.0, "Off"),
        "Ring": (0.30, "30 %"), "Burn": (0.45, "45 %"), "Cap": (1, ""), "Bend": (1, "")}
