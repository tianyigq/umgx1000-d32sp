#ifndef O_LIST_CPP__
#define O_LIST_CPP__
#include <stdlib.h>
#include <stdio.h>
#include "CmmHeader.h"
#include "olist.h"

/***************************************************************************
 * o_list_init
 * ------------------------------------------------------------------------
 * General:
 *
 *
 ***************************************************************************/
int o_list_init(o_list_t* li)
{
    if (li == NULL)
        return -1;

    memset(li, 0, sizeof(o_list_t));

    return 0; /* ok */
}

/***************************************************************************
 * o_list_special_free
 * ------------------------------------------------------------------------
 * General:
 *
 *
 ***************************************************************************/
void o_list_special_free(o_list_t* li, void*(*free_func)(void*))
{
    int  pos = 0;
    void* element = NULL;

    if (li == NULL)
        return;

    while (!o_list_eol(li, pos))
    {
        element = (void *) o_list_get(li, pos);
        o_list_remove(li, pos);

        if (free_func != NULL)
            free_func(element);
    }
}

/***************************************************************************
 * o_list_ofchar_free
 * ------------------------------------------------------------------------
 * General:
 *
 *
 ***************************************************************************/
void o_list_ofchar_free(o_list_t* li)
{
    int pos = 0;
    char *chain;

    if (li == NULL)
        return;

    while (!o_list_eol(li, pos))
    {
        chain = (char *) o_list_get(li, pos);
        o_list_remove(li, pos);
        free(chain);
    }
}

/***************************************************************************
 * o_list_size
 * ------------------------------------------------------------------------
 * General:
 *
 *
 ***************************************************************************/
int  o_list_size(const o_list_t* li)
{
    if (li != NULL)
        return li->nb_elt;
    else
        return -1;
}

/***************************************************************************
 * o_list_eol
 * ------------------------------------------------------------------------
 * General:
 *
 *
 ***************************************************************************/
int o_list_eol(const o_list_t* li, int i)
{
    if (li == NULL)
        return -1;

    if (i < li->nb_elt)
        return 0; /* not end of list */

    return 1; /* end of list */
}

/***************************************************************************
 * o_list_add
 * ------------------------------------------------------------------------
 * General:
 *
 *
 ***************************************************************************/
int o_list_add(o_list_t* li, void* el, int pos)
{
    ___node_t* ntmp = NULL;
    int   i = 0;

    if (li == NULL)
        return -1;

    if (li->nb_elt == 0)
    {

        li->node = (___node_t *) malloc(sizeof(___node_t));

        if (li->node == NULL)
            return -1;

        li->node->element = el;

        li->node->next = NULL;

        li->nb_elt++;

        return li->nb_elt;
    }

    if (pos == -1 || pos >= li->nb_elt)
    {
        /* insert at the end  */
        pos = li->nb_elt;
    }

    ntmp = li->node;  /* exist because nb_elt>0  */

    if (pos == 0)  /* pos = 0 insert before first elt  */
    {
        li->node = (___node_t *) malloc(sizeof(___node_t));

        if (li->node == NULL)
        {
            /* leave the list unchanged */
            li->node = ntmp;
            return -1;
        }

        li->node->element = el;

        li->node->next = ntmp;
        li->nb_elt++;

        return li->nb_elt;
    }

    while (pos > i + 1)
    {
        i++;

        /* when pos>i next node exist  */
        ntmp = (___node_t *) ntmp->next;
    }

    /* if pos==nb_elt next node does not exist  */
    if (pos == li->nb_elt)
    {
        ntmp->next = (___node_t *) malloc(sizeof(___node_t));

        if (ntmp->next == NULL)
            return -1; /* leave the list unchanged */

        ntmp = (___node_t *) ntmp->next;

        ntmp->element = el;

        ntmp->next = NULL;

        li->nb_elt++;

        return li->nb_elt;
    }

    /* here pos==i so next node is where we want to insert new node */
    {
        ___node_t *nextnode = (___node_t *) ntmp->next;

        ntmp->next = (___node_t *) malloc(sizeof(___node_t));

        if (ntmp->next == NULL)
        {
            /* leave the list unchanged */
            ntmp->next = nextnode;
            return -1;
        }

        ntmp = (___node_t *) ntmp->next;

        ntmp->element = el;
        ntmp->next = nextnode;
        li->nb_elt++;
    }

    return li->nb_elt;
}

/***************************************************************************
 * o_list_get
 * ------------------------------------------------------------------------
 * General:
 *
 *
 ***************************************************************************/
void* o_list_get(const o_list_t* li, int pos)
{
    ___node_t* ntmp = NULL;
    int   i = 0;

    if (li == NULL)
        return NULL;

    if (pos < 0 || pos >= li->nb_elt) //element does not exist
        return NULL;

    ntmp = li->node; //exist because nb_elt>0

    while (pos > i)
    {
        i++;
        ntmp = (___node_t*)ntmp->next;
    }

    return ntmp->element;
}


/***************************************************************************
 * o_list_remove
 * ------------------------------------------------------------------------
 * General:
 *
 *
 ***************************************************************************/
int o_list_remove(o_list_t* li, int pos)
{
    ___node_t* ntmp = NULL;
    int   i = 0;

    if (li == NULL)
        return -1;

    if (pos < 0 || pos >= li->nb_elt)
        return -1;

    ntmp = li->node; /* exist because nb_elt>0 */

    if ((pos == 0))
    {
        /* special case  */
        li->node = (___node_t *) ntmp->next;
        li->nb_elt--;

		if(ntmp)
		{
			free(ntmp);
			ntmp = NULL;
		}
        return li->nb_elt;
    }

    while (pos > i + 1)
    {
        i++;
        ntmp = (___node_t *) ntmp->next;
    }

    /* insert new node */
    {
        ___node_t* remnode = NULL;

        remnode = (___node_t *) ntmp->next;
        ntmp->next = ((___node_t *) ntmp->next)->next;

		if(remnode)
		{
			free(remnode);
			remnode = NULL;
		}
        li->nb_elt--;
    }

    return li->nb_elt;
}

int o_list_clear(o_list_t* li)
{
	while(!o_list_eol (li, 0))	o_list_remove(li,0);	
	return 0;
}		
#endif