; ------------------------------------------------------------
; Input (stdin):  <filename><spaces><character><ENTER>
; Example:         input.txt @
; Output:          <found> <iterations>\n
; found = 1 if target byte exists in file, else 0
; iterations = bytes checked until found or EOF
; ------------------------------------------------------------

section .data
    spc db " "
    nl  db 10

section .bss
    inbuf     resb 256
    filename  resb 256
    target    resb 1

    filebuf   resb 1024

    found     resd 1
    iter      resd 1

    outbuf    resb 32

section .text
    global _start

_start:
    ; read one line from stdin
    mov eax, 3              ; sys_read
    mov ebx, 0              ; stdin
    mov ecx, inbuf
    mov edx, 256
    int 0x80
    cmp eax, 0
    jle .exit0

    ; parse filename until space / tab / newline
    xor esi, esi
    xor edi, edi

.parse_name:
    cmp esi, eax
    jge .bad_input
    mov al, [inbuf + esi]
    cmp al, ' '
    je .end_name
    cmp al, 9               ; '\t'
    je .end_name
    cmp al, 10              ; '\n'
    je .bad_input
    cmp al, 13              ; '\r'
    je .bad_input
    mov [filename + edi], al
    inc esi
    inc edi
    jmp .parse_name

.end_name:
    mov byte [filename + edi], 0

    ; skip ALL spaces/tabs after filename
.skip_ws:
    inc esi
    cmp esi, eax
    jge .bad_input
    mov al, [inbuf + esi]
    cmp al, ' '
    je .skip_ws
    cmp al, 9               ; '\t'
    je .skip_ws
    cmp al, 10              ; '\n'
    je .bad_input
    cmp al, 13              ; '\r'
    je .bad_input

    ; al is now the target character
    mov [target], al

    mov dword [found], 0
    mov dword [iter], 0

    ; open(filename, O_RDONLY=0)
    mov eax, 5              ; sys_open
    mov ebx, filename
    mov ecx, 0
    mov edx, 0
    int 0x80
    cmp eax, 0
    jl .print_result
    mov ebp, eax            ; fd

.read_loop:
    mov eax, 3              ; sys_read
    mov ebx, ebp
    mov ecx, filebuf
    mov edx, 1024
    int 0x80
    cmp eax, 0
    jle .close_and_print

    xor esi, esi

.scan_loop:
    cmp esi, eax
    jge .read_loop

    mov dl, [filebuf + esi]
    inc dword [iter]
    cmp dl, [target]
    je .mark_found

    inc esi
    jmp .scan_loop

.mark_found:
    mov dword [found], 1

.close_and_print:
    mov eax, 6              ; sys_close
    mov ebx, ebp
    int 0x80

.print_result:
    mov eax, [found]
    call print_uint

    mov eax, 4              ; sys_write
    mov ebx, 1
    mov ecx, spc
    mov edx, 1
    int 0x80

    mov eax, [iter]
    call print_uint

    mov eax, 4
    mov ebx, 1
    mov ecx, nl
    mov edx, 1
    int 0x80

.exit0:
    mov eax, 1
    xor ebx, ebx
    int 0x80

.bad_input:
    mov dword [found], 0
    mov dword [iter], 0
    jmp .print_result

; ---- print eax as unsigned decimal ----
print_uint:
    mov edi, outbuf
    add edi, 31
    mov byte [edi], 0

    cmp eax, 0
    jne .conv
    dec edi
    mov byte [edi], '0'
    jmp .emit

.conv:
    mov ebx, 10
.repeat:
    xor edx, edx
    div ebx
    add dl, '0'
    dec edi
    mov [edi], dl
    test eax, eax
    jne .repeat

.emit:
    mov esi, outbuf
    add esi, 31
    sub esi, edi            ; len

    mov eax, 4
    mov ebx, 1
    mov ecx, edi
    mov edx, esi
    int 0x80
    ret
