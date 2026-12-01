#include "../DSPUtils.h"
#include <assert.h>
#include <stdio.h>

static void print_gc_list(const char *label, const gc_object_t *node) {
    printf("%s\n", label);
    if (node == NULL) {
        puts("  (empty)");
        return;
    }

    size_t index = 0;
    while (node != NULL) {
        printf("  node[%zu]: is_marked=%u, audio_buffer=%p\n",
               index++, (unsigned)node->is_marked, (void *)node->audio_buffer);
        node = node->next;
    }
}

int main(void) {
    puts("=== Exercise 10.1: reference counting ===");
    ref_buffer_t *buf = malloc(sizeof *buf);
    assert(buf != NULL);

    buf->data = malloc(4 * sizeof *buf->data);
    assert(buf->data != NULL);
    buf->size = 4;
    buf->ref_count = 1;
    printf("Created buffer: ref_count=%u, size=%u\n", buf->ref_count, buf->size);

    ref_buffer_t *shared = ref_buf_retain(buf);
    printf("After retain: same pointer=%s, ref_count=%u (expected: yes, 2)\n",
           shared == buf ? "yes" : "no", buf->ref_count);
    assert(shared == buf);
    assert(buf->ref_count == 2);

    ref_buf_release(buf);
    printf("After releasing one owner: ref_count=%u (expected: 1; still alive)\n",
           buf->ref_count);
    assert(buf->ref_count == 1);
    puts("Releasing final owner; expected to free the buffer and its data.");
    ref_buf_release(shared);
    puts("Final release returned.");

    puts("\n=== Exercise 10.2: mark-and-sweep ===");
    gc_object_t *dead_head = calloc(1, sizeof *dead_head);
    gc_object_t *survivor = calloc(1, sizeof *survivor);
    gc_object_t *dead_middle = calloc(1, sizeof *dead_middle);
    gc_object_t *dead_tail = calloc(1, sizeof *dead_tail);
    assert(dead_head != NULL && survivor != NULL);
    assert(dead_middle != NULL && dead_tail != NULL);

    dead_head->audio_buffer = calloc(4, sizeof *dead_head->audio_buffer);
    survivor->audio_buffer = calloc(4, sizeof *survivor->audio_buffer);
    dead_middle->audio_buffer = calloc(4, sizeof *dead_middle->audio_buffer);
    dead_tail->audio_buffer = calloc(4, sizeof *dead_tail->audio_buffer);
    assert(dead_head->audio_buffer != NULL && survivor->audio_buffer != NULL);
    assert(dead_middle->audio_buffer != NULL && dead_tail->audio_buffer != NULL);

    dead_head->next = survivor;
    survivor->next = dead_middle;
    dead_middle->next = dead_tail;
    survivor->is_marked = 1;

    print_gc_list("Before sweep (expected: unmarked, marked, unmarked, unmarked):",
                  dead_head);
    gc_sweep(&dead_head);
    print_gc_list("After sweep (expected: one survivor, mark reset to 0):", dead_head);

    assert(dead_head == survivor);
    assert(survivor->next == NULL);
    assert(survivor->is_marked == 0);
    puts("Sweep checks passed: unmarked nodes removed; survivor retained and reset.");

    free(survivor->audio_buffer);
    free(survivor);

    puts("\nExercise 10.1 and 10.2 checks passed.");
    return 0;
}
