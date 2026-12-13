#ifndef AMIFTP_REQGUI_H
#define AMIFTP_REQGUI_H

#include <exec/types.h>
#include <intuition/intuition.h>

/* Optional requester.class (OS 3.2). Falls back to EasyRequest / ReqTools. */
void OpenReqClass(void);
void CloseReqClass(void);

/*
 * Info/question requester. Return matches EasyRequest: 1, 2, ... then 0 for
 * the last gadget. 0 also means cancel/fail/silent.
 */
LONG AmiReqButtons(const char *title, const char *body, const char *gadgets);

/* TRUE if the user accepted a non-empty string (unless allowempty). */
BOOL AmiReqString(const char *title, const char *body, const char *gadgets,
		  char *buffer, ULONG buflen, BOOL invisible, BOOL allowempty);

#endif
