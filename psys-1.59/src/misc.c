#define MISC_G

#include <stdio.h>
#include <p2c/p2c.h>
#include <p2c/misc.h>

#ifndef LACK_GETPWNAM 
#include <pwd.h>
#endif

Void misc_upc(Char *s)
{
  for (; *s; s++)
    if (islower(*s))
      *s = toupper(*s);
}


void misc_getioerrmsg(s, i)
char *s;
long i;
{
  sprintf(s, "misc_getioerrmsg Error number %ld", i);
}

void misc_printerror(esc, ior)
long esc, ior;
{
}







#ifndef LACK_GETPWNAM 

/* tilde-expansion for platforms with passwd mechanisms.
 * this replaces a leading ~/ with the user's home directory,
 * or, ~foo with foo's home directory, if foo is a recognised user.
 */

Char *tilde_expand(s)
Char *s;
{
Char *name;
Char *ret = NULL;
int len = 0;
struct passwd *pw;

  if (*s == '~') {
    if (strlen(s) > 1)
      len = strcspn(s+1, "/");
    if (len > 0) {
      name = (Char *) Malloc(len + 1);
      strncpy(name, s+1, len);
      name[len] = '\0';
      pw = getpwnam(name);
      Free(name);
    } else {
      pw = getpwuid( geteuid() );
    } 
    if (pw != NULL) {
      ret = (Char *) Malloc(strlen(pw->pw_dir) + strlen(s) - len);
      strcpy(ret,pw->pw_dir);
      if (strlen(s) > len + 1)
        strcat(ret, s + len + 1);
    }
  }
  if (ret == NULL)
    ret = strdup(s);
  return ret; 
}

#else

/* simple tilde expansion for platforms without usernames/password mechanisms.
 * replace a leading '~' with the value of the $HOME environment variable.
 */
Char *tilde_expand(s)
Char *s;
{
Char *hp;
Char *ret = NULL;

  if (*s == '~' && (hp = getenv("HOME")) != NULL) {
    if ((ret = (Char *) Malloc(strlen(hp) + strlen(s))) != NULL) {
      strcpy(ret, hp);
      if (strlen(s) > 1)
        strcat(ret, s + 1);
    }
  }
  if (ret == NULL)
    ret = strdup(s);
  return ret;
}

#endif

