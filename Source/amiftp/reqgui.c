/*
 * Shared requesters: requester.class when present, else EasyRequest/ReqTools.
 */

#include "AmiFTP.h"
#include "gui.h"
#include "reqgui.h"

#include <classes/requester.h>
#include <proto/requester.h>

struct Library *RequesterBase = NULL;
static Object *ReqObject = NULL;

static struct Window *
req_parent(void)
{
    extern struct Window *ConnectWindow;

    if (ConnectWindow)
	return ConnectWindow;
    return MainWindow;
}

void OpenReqClass(void)
{
    if (RequesterBase)
	return;
    RequesterBase = OpenLibrary("requester.class", 44);
    if (RequesterBase == NULL)
	return;
    ReqObject = NewObject(REQUESTER_GetClass(), NULL, TAG_DONE);
    if (ReqObject == NULL) {
	CloseLibrary(RequesterBase);
	RequesterBase = NULL;
    }
}

void CloseReqClass(void)
{
    if (ReqObject) {
	DisposeObject(ReqObject);
	ReqObject = NULL;
    }
    if (RequesterBase) {
	CloseLibrary(RequesterBase);
	RequesterBase = NULL;
    }
}

LONG AmiReqButtons(const char *title, const char *body, const char *gadgets)
{
    ULONG rc;
    struct orRequest msg;
    struct TagItem tags[8];
    struct EasyStruct es;
    struct Window *win;
    extern BOOL SilentMode;
    int i;

    if (SilentMode)
	return 0;
    if (title == NULL)
	title = "AmiFTP";
    if (body == NULL)
	body = "";
    if (gadgets == NULL)
	gadgets = "_Ok";

    win = req_parent();
    i = 0;
    if (ReqObject) {
	tags[i].ti_Tag = REQ_Type;
	tags[i++].ti_Data = REQTYPE_INFO;
	tags[i].ti_Tag = REQ_TitleText;
	tags[i++].ti_Data = (ULONG)title;
	tags[i].ti_Tag = REQ_BodyText;
	tags[i++].ti_Data = (ULONG)body;
	tags[i].ti_Tag = REQ_GadgetText;
	tags[i++].ti_Data = (ULONG)gadgets;
	tags[i].ti_Tag = REQ_Image;
	tags[i++].ti_Data = REQIMAGE_QUESTION;
	tags[i].ti_Tag = TAG_DONE;
	tags[i].ti_Data = 0;
	msg.MethodID = RM_OPENREQ;
	msg.or_Attrs = tags;
	msg.or_Window = win;
	msg.or_Screen = NULL;
	rc = DoMethodA(ReqObject, (Msg)&msg);
	return (LONG)rc;
    }

    es.es_StructSize = sizeof(es);
    es.es_Flags = 0;
    es.es_Title = (STRPTR)title;
    es.es_TextFormat = (STRPTR)body;
    es.es_GadgetFormat = (STRPTR)gadgets;
    return EasyRequest(win, &es, NULL);
}

BOOL AmiReqString(const char *title, const char *body, const char *gadgets,
		  char *buffer, ULONG buflen, BOOL invisible, BOOL allowempty)
{
    ULONG rc;
    struct orRequest msg;
    struct TagItem tags[12];
    static ULONG rttags[16];
    struct Window *win;
    extern BOOL SilentMode;
    int i;

    if (SilentMode || buffer == NULL || buflen < 2)
	return FALSE;
    if (title == NULL)
	title = "AmiFTP";
    if (body == NULL)
	body = "";
    if (gadgets == NULL)
	gadgets = "_Ok|_Cancel";

    win = req_parent();
    i = 0;
    if (ReqObject) {
	tags[i].ti_Tag = REQ_Type;
	tags[i++].ti_Data = REQTYPE_STRING;
	tags[i].ti_Tag = REQ_TitleText;
	tags[i++].ti_Data = (ULONG)title;
	tags[i].ti_Tag = REQ_BodyText;
	tags[i++].ti_Data = (ULONG)body;
	tags[i].ti_Tag = REQ_GadgetText;
	tags[i++].ti_Data = (ULONG)gadgets;
	tags[i].ti_Tag = REQS_Buffer;
	tags[i++].ti_Data = (ULONG)buffer;
	tags[i].ti_Tag = REQS_MaxChars;
	tags[i++].ti_Data = buflen - 1;
	tags[i].ti_Tag = REQS_ShowDefault;
	tags[i++].ti_Data = TRUE;
	tags[i].ti_Tag = REQS_AllowEmpty;
	tags[i++].ti_Data = allowempty ? TRUE : FALSE;
	tags[i].ti_Tag = REQS_Invisible;
	tags[i++].ti_Data = invisible ? TRUE : FALSE;
	tags[i].ti_Tag = TAG_DONE;
	tags[i].ti_Data = 0;
	msg.MethodID = RM_OPENREQ;
	msg.or_Attrs = tags;
	msg.or_Window = win;
	msg.or_Screen = NULL;
	rc = DoMethodA(ReqObject, (Msg)&msg);
	if (rc == 0)
	    return FALSE;
	if (!allowempty && buffer[0] == '\0')
	    return FALSE;
	return TRUE;
    }

    /* ReqTools string requester (password/login). */
    i = 0;
    rttags[i++] = RT_Window;
    rttags[i++] = (ULONG)win;
    rttags[i++] = RT_LockWindow;
    rttags[i++] = TRUE;
    rttags[i++] = RTGS_Invisible;
    rttags[i++] = invisible ? TRUE : FALSE;
    rttags[i++] = RTGS_TextFmt;
    rttags[i++] = (ULONG)body;
    rttags[i++] = RTGS_Flags;
    rttags[i++] = GSREQF_CENTERTEXT;
    rttags[i++] = RT_ReqPos;
    rttags[i++] = REQPOS_CENTERWIN;
    rttags[i++] = TAG_END;
    rttags[i] = 0;
    if (!rtGetStringA(buffer, (ULONG)(buflen - 1), (char *)title, NULL,
		      (struct TagItem *)rttags))
	return FALSE;
    if (!allowempty && buffer[0] == '\0')
	return FALSE;
    return TRUE;
}
