/*
 * random-diglog.c --
 *
 *	Run diglog or analog with random input from the mouse and keyboard,
 *	and random commands.  This is built and run by random-test.sh.
 *
 *	Usage:  random-diglog SEED EVENTS diglog|analog [FILE.lgf]
 */

#define main diglog_main
#include PROGRAM /* diglog.c */
#undef main

#include "random-common.c"

static long events, maxevents;
static boolean analog;

static const char *commands[] = { "BOX",
				  "CAT",
				  "CENTER",
				  "CLEAR",
				  "CLOSEH",
				  "CLOSEV",
				  "CNFG",
				  "CNFG",
				  "CNFG",
				  "COPY",
				  "COPY",
				  "DEL",
				  "DEL",
				  "EXTRACT",
				  "FAST",
				  "LABEL",
				  "LIBRARY",
				  "MARKER",
				  "MIRX",
				  "MIRY",
				  "MOVE",
				  "MOVE",
				  "OPENH",
				  "OPENV",
				  "PASTE",
				  "PASTE",
				  "REFR",
				  "REFRESH",
				  "ROT",
				  "SCOPE",
				  "SCOPE",
				  "SCOPE",
				  "STATUS",
				  "STEP",
				  "TAPMODE",
				  "VLSI",
				  "YARDSTICK",
				  "ALTPOSN",
				  "ARROW",
				  "GLOW",
				  "GRID",
				  "HOME",
				  "INVISIBLE",
				  "INVLABEL",
				  "ONOFF",
				  "INVPINNUM",
				  "PROBE",
				  "PROBE",
				  "RESET",
				  "ZOOMUP",
				  "ZOOMDN",
				  "SNAP",
				  "POWER",
				  "ON",
				  "PLOT",
				  "NAME ?",
				  "NAME a",
				  "NAME b",
				  "GROUP 1 x",
				  "OFF",
				  "LOGSPC",
				  "SHOWCONFLICTS",
				  "DUMPCONFLICTS",
				  "PLOT SCOPE TIME TIME*TIME",
				  "PLOT SCOPE TIME SIN(TIME*99)",
				  "PLOT",
				  "POPUP 1 8 5 Grid GRID" };

static const char *digitalgates[] = {
    "AND",   "OR",    "NAND",  "NOR",    "INV",    "XOR",    "TO",     "FROM",
    "VDD",   "GND",   "LED",   "SWITCH", "CLOCK",  "TIME",   "KEYPAD", "7SEG",
    "PULSE", "INST1", "INST2", "DIGH",   "SRAM8K", "ASCDISP"
};

static const char *analoggates[] = { "NFET4",    "PFET4",   "NFET5", "PFET5",
				     "NFET7T",   "VDD",     "GND",   "MMETER",
				     "ISCOPE",   "VDIFF",   "IDIFF", "RESFLOAT",
				     "CAPFLOAT", "TO",      "FROM",  "TIME",
				     "CGND",     "VSWITCH", "CVDD" };


/*
 *---------------------------------------------------------------------
 * finish --
 *
 *	The end of the session: save all pages.
 *---------------------------------------------------------------------
 */

static void
finish(void)
{
    static boolean finishing = false;
    char name[40];
    long pg;

    if (finishing)
	exit(3);
    finishing = true;
    printf("\n{end}\n");
    TRY(try1);
	for (pg = 1; pg <= gg.numpages; pg++)
	{
	    sprintf(name, "final%ld.lgf", pg);
	    savepage(pg, name);
	}
    RECOVER(try1);
	printf("{escape %d}\n", P_escapecode);
    ENDTRY(try1);
    fflush(NULL);
    _exit(0);
}


/*
 *---------------------------------------------------------------------
 * countevent --
 *---------------------------------------------------------------------
 */

static void
countevent(void)
{
    events++;
    if (events > maxevents)
	finish();
}


/*
 *---------------------------------------------------------------------
 * queuecommand --
 *
 *	Give the program a command, as a macro would.
 *---------------------------------------------------------------------
 */

static void
queuecommand(void)
{
    static boolean first = true;
    char cmd[300];
    const char *gate;

    if (analog && pick(3) != 0)
	gate = analoggates[pick(COUNT(analoggates))];
    else
	gate = digitalgates[pick(COUNT(digitalgates))];
    switch (pick(16))
    {
	case 0:
	case 1:
	case 2:
	    sprintf(cmd, "MAKE %s", gate);
	    break;

	case 3:
	    sprintf(cmd, "PAGE %ld", 1 + pick(5));
	    break;

	case 4:
	    sprintf(cmd, "%s page%ld",
		    pick(3) == 0 ? "SAVE" : (pick(2) ? "LOAD" : "READ"),
		    pick(4));
	    break;

	case 5:
	    sprintf(cmd, "%s %s", pick(2) ? "GET" : "DEFINE", gate);
	    break;

	default:
	    strcpy(cmd, commands[pick(COUNT(commands))]);
	    break;
    }
    if (first) /* keep plots out of /tmp and away from the printer */
	strcpy(cmd, "LPLOT PSFILE plot.ps");
    first = false;
    printf("\n==> %s\n", cmd);
    strlist_append(&thingstodo, cmd);
}


/*
 *---------------------------------------------------------------------
 * The keyboard.
 *---------------------------------------------------------------------
 */

static const uchar keys[] = {
    '\003', '\003', '\015', '\015', KEY_DOWN, KEY_UP, KEY_LEFT, KEY_RIGHT,
    '\007', '\b',   ' ',    ' ',    'a',      'Q',    'R',      '1',
    '2',    '9',    '0',    '.',    '-',      'A',    '+',      '<',
    '>',    'b',    'y',    'n',    'Y',      'N',    'g',      'I',
    'V',    'F',    'C',    'O',    '\030',   '\031', '\032',   '\177',
    'x',    '5',    'm',    'c',    '0',      'H',    '$',      'B'
};

static boolean keyready;
static int nextkey;

boolean
m_pollkbd(void)
{
    if (events > maxevents)
	finish();
    if (!keyready)
	keyready = (pick(25) == 0);
    return keyready;
}

uchar
m_testkey(void)
{
    if (!keyready)
	return ' ';
    if (nextkey == 0)
	nextkey = keys[pick(COUNT(keys))];
    return nextkey;
}

uchar
m_inkey(void)
{
    int ch;

    countevent();
    keyready = true;
    ch = m_testkey();
    nextkey = 0;
    keyready = false;
    printf("{key %d}", ch);
    return ch;
}

uchar
m_inkeyn(void)
{
    return m_testkey();
}

char *
nc_gets(char *s)
{
    static const char *answers[] = { "", "5", "12", "abc", "Text", "N" };

    countevent();
    return strcpy(s, answers[pick(COUNT(answers))]);
}

char *
nc_fgets(char *s, int n, FILE *f)
{
    char buf[256];

    if (f != stdin)
	return fgets(s, n, f);
    nc_gets(buf);
    snprintf(s, n, "%s\n", buf);
    return s;
}


/*
 *---------------------------------------------------------------------
 * The pen.  It goes to gates, pins, wires and menus rather often.
 *---------------------------------------------------------------------
 */

static long penx = 300, peny = 300;
static boolean pendown;

static void
topoint(long x, long y)
{
    penx = x * gg.scale - gg.xoff;
    peny = y * gg.scale - gg.yoff;
}

static void
movepen(void)
{
    log_grec *g;
    log_hwrec *hw;
    log_vwrec *vw;
    long n, pin, where;

    g = NULL;
    hw = NULL;
    vw = NULL;
    if (gg.curpage > 0)
    {
	g = gg.gbase[gg.curpage - 1];
	hw = gg.hwbase[gg.curpage - 1];
	vw = gg.vwbase[gg.curpage - 1];
    }
    where = pick(40);
    if (where < 8 && g != NULL)
    {
	for (n = pick(12); n > 0 && g->next != NULL; n--)
	    g = g->next;
	pin = pick(g->kind->numpins + 1);
	if (pin < g->kind->numpins)
	    topoint(g->pinpos[pin].x, g->pinpos[pin].y);
	else
	    topoint(g->x, g->y);
    }
    else if (where < 11 && hw != NULL)
    {
	for (n = pick(8); n > 0 && hw->next != NULL; n--)
	    hw = hw->next;
	topoint(pick(2) ? hw->x1 : hw->x2, hw->y);
    }
    else if (where < 14 && vw != NULL)
    {
	for (n = pick(8); n > 0 && vw->next != NULL; n--)
	    vw = vw->next;
	topoint(vw->x, pick(2) ? vw->y1 : vw->y2);
    }
    else if (where < 19)
    {
	penx = pick(m_across + 1);
	peny = pick(m_down + 1);
    }
    else if (where < 22) /* the menus */
    {
	penx = pick(m_across + 1);
	peny = baseline + pick(m_down - baseline);
    }
    else if (where < 30)
    {
	penx += pick(80) - 40;
	peny += pick(80) - 40;
    }
}

void
m_readpen(m_tablet_info *pen)
{
    boolean wasdown = pendown;

    countevent();
    if (gg.initdone && thingstodo == NULL && pick(400) == 0)
	queuecommand();
    if (!pendown)
    {
	movepen();
	pendown = (pick(12) == 0);
    }
    else
    {
	if (pick(2) == 0)
	{
	    penx += pick(60) - 30;
	    peny += pick(60) - 30;
	}
	pendown = (pick(5) != 0);
    }
    penx = P_ibound(0L, penx, m_across);
    peny = P_ibound(0L, peny, m_down);
    pen->x = penx;
    pen->y = peny;
    pen->ax = penx * 80 / (m_across + 1);
    pen->ay = peny * 24 / (m_down + 1);
    pen->inalpha = true;
    pen->depressed = pendown;
    pen->dn = (pendown && !wasdown);
    pen->up = (wasdown && !pendown);
    pen->near_ = (pick(300) != 0);
    pen->off = !pen->near_;
    pen->moving = pick(2);
}

void
m_waitpen(m_tablet_info *pen)
{
    m_readpen(pen);
}


/*
 *---------------------------------------------------------------------
 * main --
 *---------------------------------------------------------------------
 */

int
main(int argc, char *argv[])
{
    if (argc < 4)
    {
	fprintf(stderr, "Usage: %s SEED EVENTS diglog|analog [FILE.lgf]\n",
		argv[0]);
	return 2;
    }
    setseed(atol(argv[1]));
    maxevents = atol(argv[2]);
    analog = (strcmp(argv[3], "analog") == 0);
    makewindows();
    setvbuf(stdout, NULL, _IOFBF, 1 << 20);
    return diglog_main(argc - 3, argv + 3);
}
