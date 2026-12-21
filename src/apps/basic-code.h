#ifndef DESKOS_BASIC_CODE_H
#define DESKOS_BASIC_CODE_H

#define BASIC_CODE_LIMIT 8192
#define BASIC_HEADER "\x00\x10\x43\x42\x50\x01"
#define BASIC_HEADER_SIZE 6
#define BASIC_ARRAY_SIZE 128
#define BASIC_MAX_LABELS 256

typedef struct {
    unsigned int line, offset;
} BasicLabel;

#ifdef DESKOS_BASIC_EDITOR
#define BASIC_EDITOR_ARRAYS 7
union BasicWorkspace {
    struct {
        BasicLabel labels[BASIC_MAX_LABELS], jumps[BASIC_MAX_LABELS];
    } compiler;
    int arrays[BASIC_EDITOR_ARRAYS][BASIC_ARRAY_SIZE];
};
extern union BasicWorkspace basic_workspace;
#endif

enum {
    BC_END, BC_PUSH, BC_LOAD, BC_STORE, BC_GET, BC_PUT,
    BC_ADD, BC_SUB, BC_MUL, BC_DIV, BC_MOD, BC_NEG,
    BC_EQ, BC_NE, BC_LT, BC_LE, BC_GT, BC_GE,
    BC_JUMP, BC_IF, BC_CALL, BC_RETURN, BC_PRINT, BC_TEXT, BC_NEWLINE,
    BC_CLEAR, BC_LOCATE, BC_KEY, BC_RND, BC_WAIT
};

unsigned int basic_compile(unsigned char (*read_byte)(unsigned int),
                           unsigned int size, unsigned char* output,
                           void (*progress)(void));
extern unsigned int basic_error_line;
extern unsigned int basic_error_offset;
void basic_vm_run(const unsigned char* program, unsigned int length);
void basic_vm_message(const char* text);
void basic_vm_wait(void);

#endif
