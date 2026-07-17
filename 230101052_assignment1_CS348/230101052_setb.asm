; ------------------------------------------------------------
; Count words, vowels, consonants from a text file
; Input : stdin -> filename (ENTER)
; Output: words vowels consonants ( this particular order)
; Linux x86-32, NASM, syscalls only (int 0x80)
; ------------------------------------------------------------

section .data
    spc db " "
    nl  db 10

section .bss
    inbuf   resb 256
    fname   resb 256
    fbuf    resb 1024

    words       resd 1
    vowels      resd 1
    consonants  resd 1
    in_word     resb 1

    outbuf  resb 32

section .text
    global _start

_start:
    ; read filename
    mov eax, 3              ; sys_read
    mov ebx, 0
    mov ecx, inbuf
    mov edx, 256
    int 0x80
    cmp eax, 0
    jle exit

    ; parse filename (strip newline)
    xor esi, esi
    xor edi, edi
parse_name:
    mov al, [inbuf + esi]
    cmp al, 10              ; '\n'
    je end_parse
    cmp al, 13              ; '\r'
    je end_parse
    mov [fname + edi], al
    inc esi
    inc edi
    jmp parse_name

end_parse:
    mov byte [fname + edi], 0

    ; init counters
    mov dword [words], 0
    mov dword [vowels], 0
    mov dword [consonants], 0
    mov byte  [in_word], 0

    ; open file
    mov eax, 5              ; sys_open
    mov ebx, fname
    mov ecx, 0              ; O_RDONLY
    mov edx, 0
    int 0x80
    cmp eax, 0
    jl print_result
    mov ebp, eax            ; fd

read_loop:
    ; read chunk
    mov eax, 3              ; sys_read
    mov ebx, ebp
    mov ecx, fbuf
    mov edx, 1024
    int 0x80
    cmp eax, 0
    jle close_file

    mov edi, eax            ; EDI = bytes_read (IMPORTANT)
    xor esi, esi            ; i = 0

scan_loop:
    cmp esi, edi
    jge read_loop

    mov al, [fbuf + esi]

    ; alphabet check
    cmp al, 'A'
    jl not_alpha
    cmp al, 'Z'
    jle alpha
    cmp al, 'a'
    jl not_alpha
    cmp al, 'z'
    jg not_alpha

alpha:
    ; new word?
    cmp byte [in_word], 1
    je cont_word
    mov byte [in_word], 1
    inc dword [words]

cont_word:
    call is_vowel           ; returns EAX=1 if vowel else 0
    cmp eax, 1
    je count_vowel

    inc dword [consonants]
    jmp next_char

count_vowel:
    inc dword [vowels]
    jmp next_char

not_alpha:
    mov byte [in_word], 0

next_char:
    inc esi
    jmp scan_loop

close_file:
    mov eax, 6              ; sys_close
    mov ebx, ebp
    int 0x80

print_result:
    mov eax, [words]
    call print_uint
    call print_space

    mov eax, [vowels]
    call print_uint
    call print_space

    mov eax, [consonants]
    call print_uint
    call print_nl

exit:
    mov eax, 1
    xor ebx, ebx
    int 0x80

; ------------------------------------------------------------
; is_vowel
; input : AL = character
; output: EAX = 1 if vowel else 0
; NOTE: uses BL to keep the character safe
; ------------------------------------------------------------
is_vowel:
    mov bl, al

    mov eax, 1
    cmp bl, 'A'
    je .ret
    cmp bl, 'E'
    je .ret
    cmp bl, 'I'
    je .ret
    cmp bl, 'O'
    je .ret
    cmp bl, 'U'
    je .ret
    cmp bl, 'a'
    je .ret
    cmp bl, 'e'
    je .ret
    cmp bl, 'i'
    je .ret
    cmp bl, 'o'
    je .ret
    cmp bl, 'u'
    je .ret

    xor eax, eax

.ret:
    ret

; ---------------- print helpers ----------------
print_space:
    mov eax, 4
    mov ebx, 1
    mov ecx, spc
    mov edx, 1
    int 0x80
    ret

print_nl:
    mov eax, 4
    mov ebx, 1
    mov ecx, nl
    mov edx, 1
    int 0x80
    ret

print_uint:
    mov edi, outbuf
    add edi, 31
    mov byte [edi], 0

    cmp eax, 0
    jne .loop
    dec edi
    mov byte [edi], '0'
    jmp .emit

.loop:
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
    sub esi, edi

    mov eax, 4
    mov ebx, 1
    mov ecx, edi
    mov edx, esi
    int 0x80
    ret
