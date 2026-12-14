

extern void recolor_log_cursors(int color, int force);
extern void choose_log_cursor(int curs);
extern void init_X_screen(void);
extern void showmanual(char *filename, char *heading);

/* A procedure that can be found by its name with findprocedure() */
struct ext_proc
{
    char *name;
    void (*proc)(void); /* cast to the real type before it is called */
};

#define PROCEDURE(proc) { #proc, (void (*)(void))(proc) }

/* Ends with a NULL name.  Each program has its own table. */
extern const struct ext_proc ext_proc_table[];

extern boolean findprocedure(char *name, void (**proc)(void));
