; ------------------------------------------------------------
; Transpose of an N x N matrix (N <= 9)
; Input : N then N*N single-digit integers (0-9) 
; Output: Transposed matrix
; ------------------------------------------------------------

section .data
    outcell db '0', ' '       ; digit + space
    nl      db 10

section .bss
    inbuf   resb 512
    n       resd 1            ; store N as dword for easy math
    mat     resb 81           ; max 9x9
    trans   resb 81

section .text
    global _start

_start:
    ; -------- read input (one shot) --------
    mov eax, 3                ; sys_read
    mov ebx, 0                ; stdin
    mov ecx, inbuf
    mov edx, 512
    int 0x80
    cmp eax, 0
    jle .exit

    ; -------- parse N (first digit found) --------
    xor esi, esi              ; index in inbuf
.find_n:
    mov al, [inbuf + esi]
    cmp al, '0'
    jl .n_next
    cmp al, '9'
    jg .n_next
    sub al, '0'
    movzx eax, al
    mov [n], eax
    inc esi                   ; move past N char
    jmp .read_matrix
.n_next:
    inc esi
    jmp .find_n

    ; -------- parse N*N digits into mat --------
.read_matrix:
    mov eax, [n]
    imul eax, eax             ; eax = N*N
    mov ebp, eax              ; total numbers to read

    xor edi, edi              ; count read so far (0..N*N-1)
.next_digit:
    cmp edi, ebp
    jge .transpose

    mov al, [inbuf + esi]
    cmp al, 0
    je .transpose             ; input ended early (still proceed)

    cmp al, '0'
    jl .skip
    cmp al, '9'
    jg .skip

    sub al, '0'
    mov [mat + edi], al
    inc edi
.skip:
    inc esi
    jmp .next_digit

    ; -------- compute transpose --------
.transpose:
    ; for i = 0..N-1
    xor esi, esi              ; i
.outer:
    mov eax, [n]
    cmp esi, eax
    jge .print

    xor edi, edi              ; j
.inner:
    mov eax, [n]
    cmp edi, eax
    jge .next_row

    ; src = i*N + j
    mov eax, esi
    imul eax, dword [n]
    add eax, edi
    mov bl, [mat + eax]       ; bl = mat[i][j]

    ; dst = j*N + i
    mov eax, edi
    imul eax, dword [n]
    add eax, esi
    mov [trans + eax], bl

    inc edi
    jmp .inner

.next_row:
    inc esi
    jmp .outer

    ; -------- print transposed matrix --------
.print:
    xor esi, esi              ; i
.p_outer:
    mov eax, [n]
    cmp esi, eax
    jge .exit

    xor edi, edi              ; j
.p_inner:
    mov eax, [n]
    cmp edi, eax
    jge .newline

    ; idx = i*N + j
    mov eax, esi
    imul eax, dword [n]
    add eax, edi

    mov al, [trans + eax]
    add al, '0'
    mov [outcell], al         ; set digit char, keep space as is

    ; write 2 bytes: "<digit><space>"
    mov eax, 4                ; sys_write
    mov ebx, 1                ; stdout
    mov ecx, outcell
    mov edx, 2
    int 0x80

    inc edi
    jmp .p_inner

.newline:
    mov eax, 4
    mov ebx, 1
    mov ecx, nl
    mov edx, 1
    int 0x80

    inc esi
    jmp .p_outer

.exit:
    mov eax, 1                ; sys_exit
    xor ebx, ebx
    int 0x80
