/*
 * random-loged.c --
 *
 *	Run loged with random commands, and random input from the mouse and
 *	keyboard.  This is built and run by random-test.sh.
 *
 *	Usage:  random-loged SEED EVENTS FILE.gate
 */

#define main loged_main
#include PROGRAM /* loged.c */
#undef main

#include "random-common.c"

static long budget; /* events that are left for this command */
static boolean labeling;


/*
 *---------------------------------------------------------------------
 * The keyboard.  When the events are used up, it gives the key that ends
 * the command.
 *---------------------------------------------------------------------
 */

static const uchar drawkeys[] = "][<>CSXL? 5QNP+-!N][][LL<><> ";

static const uchar labelkeys[] = { '\007', '\b',   KEY_RIGHT, KEY_UP,    '\n',
				   '\002', '\006', '\004',    '\005',    '\001',
				   '\015', 'a',    'b',       '(',       'B',
				   'I',    ':',    '"',       '\015',    KEY_UP,
				   '\n',   'x',    KEY_RIGHT, KEY_RIGHT, 'y' };

boolean
m_pollkbd(void)
{
    return (budget <= 0 || pick(12) == 0);
}

uchar
m_inkey(void)
{
    int ch;

    if (budget <= 0)
    {
	/* the last two answer a question, if there is one */
	static const uchar last[] = { '\003', 'Q', 'N' };

	ch = last[labeling ? 0 : -budget % 3];
    }
    else if (labeling)
	ch = labelkeys[pick(COUNT(labelkeys))];
    else
	ch = drawkeys[pick(COUNT(drawkeys) - 1)];
    budget--;
    printf("{key %d}", ch);
    return ch;
}

uchar
m_inkeyn(void)
{
    return m_inkey();
}

uchar
m_testkey(void)
{
    return ' ';
}

char *
nc_gets(char *s)
{
    static const char *answers[] = { "",  "5", "12",  "300", "abc",
				     "N", "Y", "INV", "0",   "a (b) \\c" };

    budget--;
    strcpy(s, answers[pick(COUNT(answers))]);
    printf("{answer %s}", s);
    return s;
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
 * m_waitpen --
 *
 *	The pen goes to pins and vectors rather often.
 *---------------------------------------------------------------------
 */

void
m_waitpen(m_tablet_info *p)
{
    long i, where;

    p->moving = true;
    if (budget-- <= 0)
    {
	/* on END, to stop drawing */
	p->x = msg_end + 2;
	p->y = msgy + 3;
	p->near_ = false;
	p->dn = true;
	p->depressed = false;
	return;
    }
    where = pick(20);
    if (where < 7 && kind.numpins > 0)
    {
	i = pick(kind.numpins);
	p->x = gridx + kind.pin[i].x * gridspc;
	p->y = gridy + kind.pin[i].y * gridspc;
    }
    else if (where < 11 && kind.numvects > 0)
    {
	i = pick(kind.numvects);
	p->x = gridx + kind.vector[i].x1 * gridspc;
	p->y = gridy + kind.vector[i].y1 * gridspc;
    }
    else if (where < 16)
    {
	p->x = gridleft + pick(gridright - gridleft + 1);
	p->y = gridtop + pick(gridbot - gridtop + 1);
    }
    else if (where < 18) /* the pin numbers */
    {
	p->x = pick(24);
	p->y = pick(msgy);
    }
    else /* the menus */
    {
	p->x = pick(m_across);
	p->y = msgy + pick(msgheight + 3);
    }
    p->depressed = (pick(4) != 0);
    p->dn = (pick(3) == 0);
    p->near_ = (pick(60) != 0);
}

void
m_readpen(m_tablet_info *p)
{
    m_waitpen(p);
}


/*
 *---------------------------------------------------------------------
 * runcommand --
 *
 *	Run a command and print the gate that is being edited.
 *---------------------------------------------------------------------
 */

static void
runcommand(const char *s)
{
    char cmd[300];

    strcpy(cmd, s);
    printf("\n==> %s\n", cmd);
    menuflag = false;
    needrefr = false;
    errorflag = false;
    drawmode = 0;
    labeling = (strncmp(cmd, "label", 5) == 0);
    TRY(try1);
	docommand(cmd);
    RECOVER(try1);
	printf("{escape %d}\n", P_escapecode);
    ENDTRY(try1);
    if (curkind != NULL)
    {
	printf("\n");
	writeit(&kind, stdout);
    }
}


/*
 *---------------------------------------------------------------------
 * randomcommand --
 *---------------------------------------------------------------------
 */

static void
randomcommand(void)
{
    static const char *others[] = { "lib",
				    "lib *4;",
				    "lib 7%0",
				    "lib a? b*",
				    "lib ;3",
				    "lib *;12",
				    "flag",
				    "flag nof",
				    "group 3",
				    "memory",
				    "simtype",
				    "connect",
				    "write",
				    "dump gate.ps",
				    "lib a+(b)",
				    "next",
				    "prev",
				    "read all",
				    "write all.text *",
				    "do inv* simtype",
				    "save saved.gate" };
    char cmd[300];
    const char *name;
    krec *k;
    long n, numpins;

    n = 0;
    for (k = kbase; k != NULL; k = k->next)
	n++;
    name = "INV";
    if (n > 0)
    {
	k = kbase;
	for (n = pick(n); n > 0; n--)
	    k = k->next;
	name = k->name;
    }
    numpins = (curkind != NULL) ? kind.numpins + 2 : 2;
    switch (pick(18))
    {
	case 0:
	case 1:
	case 2:
	    sprintf(cmd, "gate %s", name);
	    break;

	case 3:
	case 4:
	case 5:
	case 6:
	case 7:
	    strcpy(cmd, "draw");
	    break;

	case 8:
	    strcpy(cmd, "label");
	    break;

	case 9:
	case 10:
	    sprintf(cmd, "connect %ld %ld", pick(numpins), pick(numpins));
	    break;

	case 11:
	    sprintf(cmd, "connect %ld", pick(numpins));
	    break;

	case 12:
	    sprintf(cmd, "simtype %ld %ld", pick(300), pick(numpins));
	    break;

	case 13:
	    sprintf(cmd, "copy C%ld", pick(5));
	    break;

	case 14:
	    sprintf(cmd, "load saved.gate %s", name);
	    break;

	default:
	    strcpy(cmd, others[pick(COUNT(others))]);
	    break;
    }
    budget = 20 + pick(300);
    runcommand(cmd);
}


/*
 *---------------------------------------------------------------------
 * main --
 *---------------------------------------------------------------------
 */

int
main(int argc, char *argv[])
{
    char cmd[300];
    long i, count;

    if (argc != 4)
    {
	fprintf(stderr, "Usage: %s SEED EVENTS FILE.gate\n", argv[0]);
	return 2;
    }
    setseed(atol(argv[1]));
    count = atol(argv[2]) / 150; /* the events in an average command */
    makewindows();
    setvbuf(stdout, NULL, _IOFBF, 1 << 20);
    gg.actstr = malloc(256);
    gg.host = log_host_loged;
    gg.quiet = true;
    veckind = 'v';
    curcolor = 1;
    savedflag = true;
    initscreen();
    autoscale(1L);
    snprintf(cmd, sizeof(cmd), "load %s", argv[3]);
    runcommand(cmd);
    for (i = 0; i < count; i++)
	randomcommand();
    runcommand("write all.text *");
    runcommand("save saved.gate");
    fflush(NULL);
    return 0;
}
