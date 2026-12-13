#ifndef FILEPACK_H
#define FILEPACK_H


#include <p2c/sysglobals.h>

/* homeless orphans */

#include <p2c/misc.h>


typedef enum
{
    fp_keepit,
    fp_purgeit
} fp_closecode;


extern void fp_volumes(char **v);
extern void fp_filecopy(char *filename1, char *filename2, int writeover);
extern void fp_filecopy2(char *filename1, char *filename2, int writeover,
			 int saveDate);
extern void fp_duplicate(char *filename1, char *filename2, int purgeold);
extern void fp_change(char *filename1, char *filename2);
extern void fp_makefile(char *filename);
extern void fp_makedir(char *filename);
extern void fp_remove(char *filename);
extern void fp_prefix(char *filename, int unitonly, int sysvol);
extern boolean fp_f_readable(char *filename);
extern boolean fp_f_exists(char *filename);
extern void fp_f_flush(fib *outfib);
extern void fp_stat(char *path, misc_catentry *cat);
extern void fp_fstat(fib *f, misc_catentry *cat);
extern void fp_setFileTimes(char *fn, int set_access, int set_create,
			    misc_catentry *cat);
extern void fp_fSetFileTimes(fib *f, int set_access, int set_create,
			     misc_catentry *cat);
extern void fp_open_parentdir(fib *dirfib, char *dirname,
			      misc_catentry *dirinfo);
extern void fp_open_dir0(fib *dirfib, char *dirname, misc_catentry *dirinfo);
extern void fp_close_pass(fib *pfib);
extern void fp_open_pass(fib *pfib, char *fname, misc_passentry **owords);
extern void fp_cat_pass(fib *pfib, short *numpass, misc_passentry *pwords);
extern void fp_add_pass(fib *pfib, misc_passentry *entry_);
extern void fp_bits_to_words(long b, misc_passentry *ow, char *s);
extern void fp_words_to_bits(char *s, misc_passentry *ow, long *b);
extern void fp_iocheck(void);
extern void fp_badio(int iocode);
extern void fp_setup_fib(char *filename, fib *lfib, int needdirec);
extern void fp_openinfile(fib *infib, char *filename);
extern void fp_openoutfile(fib *outfib, char *filename);
extern void fp_closeinfile(fib *infib);
extern void fp_closeoutfile(fib *outfib, int option);
extern long fp_uwrite(fib *f, char *buffer, long request);
extern long fp_uread(fib *f, char *buffer, long request);


#endif /* FILEPACK_H */

/* End. */
