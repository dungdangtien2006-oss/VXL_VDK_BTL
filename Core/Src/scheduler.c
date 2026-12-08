#include "scheduler.h"

#define SCH_NULL_IDX (-1)

typedef struct {
    sTask   item;
    int16_t next;
} SchNode_t;

static SchNode_t g_node_pool[SCH_MAX_TASKS];
static int16_t   g_active_head = SCH_NULL_IDX;
static int16_t   g_free_head   = SCH_NULL_IDX;
static uint32_t  g_id_counter  = 1U;

static int16_t pool_alloc_node(void) {
    if (g_free_head == SCH_NULL_IDX) {
        return SCH_NULL_IDX;
    }
    int16_t slot = g_free_head;
    g_free_head = g_node_pool[slot].next;
    g_node_pool[slot].next = SCH_NULL_IDX;
    return slot;
}

static void pool_release_node(int16_t slot) {
    g_node_pool[slot].item.pTask  = 0;
    g_node_pool[slot].item.Delay  = 0U;
    g_node_pool[slot].item.Period = 0U;
    g_node_pool[slot].item.RunMe  = 0U;
    g_node_pool[slot].item.TaskID = NO_TASK_ID;
    g_node_pool[slot].next        = g_free_head;
    g_free_head = slot;
}

static void insert_node_sorted(int16_t slot, uint32_t delay_ticks) {
    int16_t  prev = SCH_NULL_IDX;
    int16_t  curr = g_active_head;
    uint32_t remaining = delay_ticks;

    while (curr != SCH_NULL_IDX && g_node_pool[curr].item.Delay <= remaining) {
        remaining -= g_node_pool[curr].item.Delay;
        prev = curr;
        curr = g_node_pool[curr].next;
    }

    g_node_pool[slot].item.Delay = remaining;
    g_node_pool[slot].item.RunMe = (delay_ticks == 0U) ? 1U : 0U;
    g_node_pool[slot].next       = curr;

    if (curr != SCH_NULL_IDX) {
        g_node_pool[curr].item.Delay -= remaining;
    }

    if (prev == SCH_NULL_IDX) {
        g_active_head = slot;
    } else {
        g_node_pool[prev].next = slot;
    }
}

void SCH_Init(void) {
    g_active_head = SCH_NULL_IDX;
    g_free_head   = 0;
    g_id_counter  = 1U;

    for (uint32_t i = 0U; i < SCH_MAX_TASKS; i++) {
        g_node_pool[i].item.pTask  = 0;
        g_node_pool[i].item.Delay  = 0U;
        g_node_pool[i].item.Period = 0U;
        g_node_pool[i].item.RunMe  = 0U;
        g_node_pool[i].item.TaskID = NO_TASK_ID;
        g_node_pool[i].next        = (i + 1U < SCH_MAX_TASKS) ? (int16_t)(i + 1U) : SCH_NULL_IDX;
    }
}

void SCH_Update(void) {
    if (g_active_head == SCH_NULL_IDX) {
        return;
    }

    sTask *head_task = &g_node_pool[g_active_head].item;
    if (head_task->Delay > 0U) {
        head_task->Delay--;
    }
    if (head_task->Delay == 0U) {
        head_task->RunMe = 1U;
    }
}

uint32_t SCH_Add_Task(void (*pFunction)(void), uint32_t DELAY, uint32_t PERIOD) {
    if (pFunction == 0) {
        return NO_TASK_ID;
    }

    int16_t slot = pool_alloc_node();
    if (slot == SCH_NULL_IDX) {
        return NO_TASK_ID;
    }

    uint32_t assigned_id = g_id_counter++;
    if (g_id_counter == NO_TASK_ID) {
        g_id_counter = 1U;
    }

    g_node_pool[slot].item.pTask  = pFunction;
    g_node_pool[slot].item.Period = PERIOD;
    g_node_pool[slot].item.TaskID = assigned_id;

    insert_node_sorted(slot, DELAY);
    return assigned_id;
}

uint8_t SCH_Delete_Task(uint32_t taskID) {
    if (taskID == NO_TASK_ID || g_active_head == SCH_NULL_IDX) {
        return 0U;
    }

    int16_t prev = SCH_NULL_IDX;
    int16_t curr = g_active_head;

    while (curr != SCH_NULL_IDX && g_node_pool[curr].item.TaskID != taskID) {
        prev = curr;
        curr = g_node_pool[curr].next;
    }

    if (curr == SCH_NULL_IDX) {
        return 0U;
    }

    int16_t next_slot = g_node_pool[curr].next;
    if (next_slot != SCH_NULL_IDX) {
        g_node_pool[next_slot].item.Delay += g_node_pool[curr].item.Delay;
        if (g_node_pool[next_slot].item.Delay > 0U) {
            g_node_pool[next_slot].item.RunMe = 0U;
        }
    }

    if (prev == SCH_NULL_IDX) {
        g_active_head = next_slot;
    } else {
        g_node_pool[prev].next = next_slot;
    }

    pool_release_node(curr);
    return 1U;
}

void SCH_Dispatch_Tasks(void) {
    while (g_active_head != SCH_NULL_IDX && g_node_pool[g_active_head].item.RunMe > 0U) {
        int16_t        slot   = g_active_head;
        TaskCallback_t fn     = g_node_pool[slot].item.pTask;
        uint32_t       period = g_node_pool[slot].item.Period;

        /* Pop head in O(1) */
        g_active_head = g_node_pool[slot].next;
        g_node_pool[slot].next       = SCH_NULL_IDX;
        g_node_pool[slot].item.RunMe = 0U;

        /* Promote next due task sharing the same tick */
        if (g_active_head != SCH_NULL_IDX && g_node_pool[g_active_head].item.Delay == 0U) {
            g_node_pool[g_active_head].item.RunMe = 1U;
        }

        if (fn != 0) {
            fn();
        }

        if (period > 0U) {
            insert_node_sorted(slot, period);
        } else {
            /* One-shot task: automatically reclaim node */
            pool_release_node(slot);
        }
    }
}
