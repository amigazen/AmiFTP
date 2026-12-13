/* RCS Id: $Id: cache.c 1.692 1996/07/20 00:28:38 lilja Exp $
   Locked version: $Revision: 1.692 $
*/

#include "AmiFTP.h"
#include "gui.h"

static void UpdateCList(void);

static struct List CacheList;
struct List clist;

static numcachedirs;

void InitCache(void)
{
    NewList(&CacheList);
    NewList(&clist);
    if (MainWin_Object) {
	SetAttrs(MG_List[MG_CacheList], CHOOSER_Labels, &clist, TAG_DONE);
    }
    numcachedirs=0;
}

void ReleaseAllFileLists(void)
{
    if (MainWin_Object)
	DetachToolList();
    ClearCache(TRUE);
}

void SyncFileListCache(void)
{
    struct CacheNode *cnode;

    if (!connected || !FileList || !CurrentState.CurrentRemoteDir[0])
	return;
    /* sort_filelist() may have already freed the old List header the cache
     * held; only replace the pointer, do not free through the dangling one. */
    cnode=(struct CacheNode *)FindName(&CacheList, CurrentState.CurrentRemoteDir);
    if (cnode) {
	cnode->dirlist=FileList;
	UpdateCList();
	return;
    }
    AddCacheEntry(FileList, CurrentState.CurrentRemoteDir);
}

void OrphanCacheFileList(struct List *dirlist)
{
    struct CacheNode *node;

    if (!dirlist)
	return;
    for (node=(struct CacheNode *)GetHead(&CacheList);
	 node && node->cn_Node.ln_Succ;
	 node=(struct CacheNode *)GetSucc((struct Node *)node)) {
	if (node->dirlist==dirlist)
	  node->dirlist=NULL;
    }
}

void ClearCache(BOOL all)
{
    struct CacheNode *node;
    struct CacheNode *next;

    if (all) {
	while (node=(struct CacheNode *)RemHead(&CacheList)) {
	    FreeCacheEntry(node);
	    numcachedirs--;
	}
	/* Current listing may not be in cache (e.g. after sort_filelist). */
	if (FileList) {
	    struct List *fl;

	    fl=FileList;
	    FileList=NULL;
	    free_dirlist(fl);
	    free(fl);
	}
    }
    else {
	for (node=(struct CacheNode *)GetHead(&CacheList);
	     node && node->cn_Node.ln_Succ; node=next) {
	    next=(struct CacheNode *)GetSucc((struct Node *)node);
	    if (node->dirlist==FileList)
	      continue;
	    Remove((struct Node *)node);
	    FreeCacheEntry(node);
	    numcachedirs--;
	}
    }
    UpdateCList();
}

void RemoveCacheEntry(char *dirname)
{
    struct Node *cacheentry;
    if (cacheentry=FindName(&CacheList, dirname)) {
	Remove(cacheentry);
	FreeCacheEntry((struct CacheNode *)cacheentry);
	numcachedirs--;
    }
    UpdateCList();
}

void FreeCacheEntry(struct CacheNode *cnode)
{
    if (cnode) {
	free(cnode->cn_Node.ln_Name);
	if (cnode->dirlist) {
	    if (cnode->dirlist == FileList) {
		DetachToolList();
		FileList = NULL;
	    }
	    free_dirlist(cnode->dirlist);
	    free(cnode->dirlist);
	}
	free(cnode);
    }
}

void AddCacheEntry(struct List *dirlist, char *name)
{
    struct CacheNode *cnode;
    if (cnode=(struct CacheNode *)FindName(&CacheList, name)) {
	Remove(cnode);
	free(cnode->cn_Node.ln_Name);
	if (cnode->dirlist) {
	    if (cnode->dirlist == FileList) {
		DetachToolList();
		FileList = NULL;
	    }
	    free_dirlist(cnode->dirlist);
	    free(cnode->dirlist);
	}
	cnode->cn_Node.ln_Name=strdup(name);
	cnode->dirlist=dirlist;
	AddHead(&CacheList,cnode);
    }
    else {
	if (numcachedirs>=MainPrefs.mp_CacheSize) {
	    cnode=(struct CacheNode *)RemTail(&CacheList);
	    free(cnode->cn_Node.ln_Name);
	    if (cnode->dirlist) {
		if (cnode->dirlist == FileList) {
		    DetachToolList();
		    FileList = NULL;
		}
		free_dirlist(cnode->dirlist);
		free(cnode->dirlist);
	    }
	    memset(cnode,0,sizeof(struct CacheNode));
	    numcachedirs--;
	}
	if (!cnode)
	  cnode=calloc(sizeof(struct CacheNode), 1);
	if (cnode) {
	    cnode->cn_Node.ln_Name=strdup(name);
	    cnode->dirlist=dirlist;
	    AddHead(&CacheList,cnode);
	    numcachedirs++;
	}
    }
    UpdateCList();
}

struct List *LookupCache(char *name)
{
    struct CacheNode *cnode;

    if (cnode=(struct CacheNode *)FindName(&CacheList, name)) {
	Remove(cnode);
	AddHead(&CacheList, cnode);
	UpdateCList();
	return cnode->dirlist;
    }
    else
      return NULL;
}

static void UpdateCList()
{
    struct Node *node;
    struct Node *cnode;

    /* Detach chooser labels before freeing nodes; skip GUI after window dispose. */
    if (MainWin_Object)
	SetAttrs(MG_List[MG_CacheList], CHOOSER_Labels, ~0, TAG_DONE);
    while (node=RemHead(&clist))
      FreeChooserNode(node);
    /* Stop before lh_Tail: ln_Succ is NULL on the list tail sentinel only. */
    for (cnode=GetHead(&CacheList); cnode && cnode->ln_Succ; cnode=GetSucc(cnode)) {
	if (node=AllocChooserNode(CNA_Text, cnode->ln_Name, TAG_DONE))
	  AddTail(&clist, node);
    }

    if (MainWin_Object)
	SetAttrs(MG_List[MG_CacheList], CHOOSER_Labels, &clist,
		 CHOOSER_AutoFit, TRUE, TAG_DONE);
}
