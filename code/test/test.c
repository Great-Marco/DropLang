
#include <stdio.h>
#include <stdlib.h>
#include <gm_list.h>


struct array
{
    gm_list_t list;
    int data;
};
typedef struct array   array_t;


array_t* init(int data)
{
    array_t* p = malloc(sizeof(struct array));
    if(!p)
    {
        printf("malloc fail");
        return NULL;
    }
    
    gm_list_init(&p->list);
    p->data = data;

    return p;

}


void insert(array_t* array, int data)
{
    array_t *tmp = init(data);
    gm_list_insert_tail(&array->list, &tmp->list);
}

void show(array_t *array)
{
    gm_list_p pos = NULL;
    array_t *tmp = NULL;
    gm_list_for_each(pos, &array->list)
    {
        tmp = gm_list_entry(pos, struct array, list);
        if(tmp)
        {
           printf("%d ", tmp->data);
        }
    }

    printf("\n");
}

void delete(array_t* array)
{
    //gm_list_remove(&array->list);
}


int main()
{
    array_t *head = init(-1);
    if(!head)
    {
        printf("head init fail");
        return -1;
    }

    for(int i = 0; i < 10; i++)
    {
        insert(head, i);
    }

    show(head);

    for(int i = 0; i < 3; i++)
    {
        gm_list_p tmp = head->list.next;
        gm_list_remove(tmp);
        free(tmp);
    }

    show(head);

    return 0;
}