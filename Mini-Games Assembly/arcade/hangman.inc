; HANGMAN.INC - Game 1: Hangman (included by main.asm)

hm_MAX_WRONG    EQU 6
hm_NUM_WORDS    EQU 10

.DATA
hm_w0   db 'ASSEMBLY$'
hm_w1   db 'REGISTER$'
hm_w2   db 'POINTER$'
hm_w3   db 'BINARY$'
hm_w4   db 'MEMORY$'
hm_w5   db 'COMPILER$'
hm_w6   db 'KERNEL$'
hm_w7   db 'BUFFER$'
hm_w8   db 'INTERRUPT$'
hm_w9   db 'SEGMENT$'
hm_words dw hm_w0, hm_w1, hm_w2, hm_w3, hm_w4
         dw hm_w5, hm_w6, hm_w7, hm_w8, hm_w9

hm_word_ptr  dw 0
hm_word_len  db 0
hm_found     db 0
hm_wrong     db 0
hm_revealed  db 16 dup(0)           ; 1 = position revealed
hm_guessed   db 26 dup(0)           ; 1 = letter 'A'+i tried
hm_msg       dw 0

; Gallows and body parts (head, body, arms, legs)
hm_g_top     db '+-----+$'
hm_g_rope    db '|     |$'
hm_g_pole    db '|$'
hm_g_base    db '===========$'
hm_part_row  db 5, 6, 6, 6, 7, 7
hm_part_col  db 14, 14, 13, 15, 13, 15
hm_part_chr  db 'O', '|', '/', 5Ch, '/', 5Ch    ; 5Ch = '\'

hm_title     db '=====================  H A N G M A N  =====================$'
hm_lbl_word  db 'WORD    : $'
hm_lbl_lives db 'LIVES   : $'
hm_lbl_guess db 'GUESSED : $'
hm_lbl_wrong db 'WRONG   : $'
hm_of_six    db ' / 6$'
hm_prompt    db 'Guess a letter (A-Z, ESC = menu): $'
hm_m_good    db '>> Nice! That letter is in the word.$'
hm_m_bad     db '>> Nope! The hangman grows...$'
hm_m_dup     db '>> You already tried that letter.$'
hm_m_inv     db '>> Please type a letter A-Z.$'
hm_m_start   db '>> Guess the secret computer-science word!$'
hm_win_msg   db '*** YOU WIN! You saved the hangman! ***$'
hm_lose_msg  db '*** GAME OVER! The word was: $'
hm_lose_end  db ' ***$'
hm_again     db 'Press [R] to play again, ESC/any other key for the menu.$'

.CODE

; Main Hangman game procedure
HANGMAN_GAME PROC
        push ax
        push bx
        push cx
        push dx
        push si
        push di

hm_new_round:
        ; Reset round state
        mov  hm_wrong, 0
        mov  hm_found, 0
        mov  hm_msg, OFFSET hm_m_start
        xor  bx, bx
hm_clr_rev:
        mov  hm_revealed[bx], 0
        inc  bx
        cmp  bx, 16
        jb   hm_clr_rev
        xor  bx, bx
hm_clr_gue:
        mov  hm_guessed[bx], 0
        inc  bx
        cmp  bx, 26
        jb   hm_clr_gue

        ; Pick random word and measure length
        mov  bl, hm_NUM_WORDS
        call GET_RANDOM
        xor  ah, ah
        shl  ax, 1
        mov  bx, ax
        mov  si, hm_words[bx]
        mov  hm_word_ptr, si
        xor  cx, cx
hm_len_loop:
        cmp  BYTE PTR [si], '$'
        je   hm_len_done
        inc  si
        inc  cx
        jmp  hm_len_loop
hm_len_done:
        mov  hm_word_len, cl

hm_turn:
        call HM_DRAW

        mov  al, hm_found
        cmp  al, hm_word_len
        jne  hm_not_won
        jmp  hm_win
hm_not_won:
        cmp  hm_wrong, hm_MAX_WRONG
        jb   hm_input
        jmp  hm_lose

hm_input:
        mov  ah, 01h
        int  21h
        cmp  al, 0                  ; skip extended key scan code
        jne  hm_chk_esc
        mov  ah, 08h
        int  21h
        jmp  hm_invalid
hm_chk_esc:
        cmp  al, 1Bh
        jne  hm_chk_case
        jmp  hm_exit
hm_chk_case:
        cmp  al, 'a'                ; auto-uppercase
        jb   hm_chk_upper
        cmp  al, 'z'
        ja   hm_invalid
        sub  al, 20h
hm_chk_upper:
        cmp  al, 'A'
        jb   hm_invalid
        cmp  al, 'Z'
        ja   hm_invalid

        ; Ignore duplicate guesses
        mov  bl, al
        sub  bl, 'A'
        xor  bh, bh
        cmp  hm_guessed[bx], 0
        je   hm_new_letter
        mov  hm_msg, OFFSET hm_m_dup
        jmp  hm_turn

hm_invalid:
        mov  hm_msg, OFFSET hm_m_inv
        jmp  hm_turn

hm_new_letter:
        mov  hm_guessed[bx], 1
        mov  si, hm_word_ptr
        xor  bx, bx
        xor  dl, dl                 ; DL = 1 if letter matched
        mov  cl, hm_word_len
        xor  ch, ch
hm_scan:
        cmp  [bx+si], al
        jne  hm_scan_next
        mov  hm_revealed[bx], 1
        inc  hm_found
        mov  dl, 1
hm_scan_next:
        inc  bx
        loop hm_scan

        cmp  dl, 0
        jne  hm_hit
        inc  hm_wrong
        mov  hm_msg, OFFSET hm_m_bad
        jmp  hm_turn
hm_hit:
        mov  hm_msg, OFFSET hm_m_good
        jmp  hm_turn

hm_win:
        mov  dh, 19
        mov  dl, 20
        mov  si, OFFSET hm_win_msg
        call PRINT_STR_AT
        jmp  hm_ask

hm_lose:
        mov  dh, 19
        mov  dl, 16
        mov  si, OFFSET hm_lose_msg
        call PRINT_STR_AT
        mov  dx, hm_word_ptr
        call PRINT_STR
        mov  dx, OFFSET hm_lose_end
        call PRINT_STR

hm_ask:
        mov  dh, 21
        mov  dl, 12
        mov  si, OFFSET hm_again
        call PRINT_STR_AT
        call READ_KEY_UPPER
        cmp  al, 'R'
        jne  hm_exit
        jmp  hm_new_round

hm_exit:
        pop  di
        pop  si
        pop  dx
        pop  cx
        pop  bx
        pop  ax
        ret
HANGMAN_GAME ENDP

; Draw full Hangman screen; leaves cursor at guess prompt
HM_DRAW PROC
        push ax
        push bx
        push cx
        push dx
        push si

        call CLEAR_SCREEN

        mov  dh, 1
        mov  dl, 10
        mov  si, OFFSET hm_title
        call PRINT_STR_AT

        ; Gallows frame
        mov  dh, 3
        mov  dl, 8
        mov  si, OFFSET hm_g_top
        call PRINT_STR_AT
        mov  dh, 4
        mov  si, OFFSET hm_g_rope
        call PRINT_STR_AT
        mov  si, OFFSET hm_g_pole
        mov  dh, 5
hm_d_pole:
        call PRINT_STR_AT
        inc  dh
        cmp  dh, 10
        jb   hm_d_pole
        mov  dh, 10
        mov  dl, 5
        mov  si, OFFSET hm_g_base
        call PRINT_STR_AT

        ; Body parts (one per wrong guess)
        xor  bx, bx
hm_d_part:
        cmp  bl, hm_wrong
        jae  hm_d_parts_done
        mov  dh, hm_part_row[bx]
        mov  dl, hm_part_col[bx]
        call SET_CURSOR
        mov  dl, hm_part_chr[bx]
        call PRINT_CHAR
        inc  bx
        jmp  hm_d_part
hm_d_parts_done:

        ; Masked word
        mov  dh, 4
        mov  dl, 30
        mov  si, OFFSET hm_lbl_word
        call PRINT_STR_AT
        mov  si, hm_word_ptr
        xor  bx, bx
        mov  cl, hm_word_len
        xor  ch, ch
hm_d_word:
        mov  dl, '_'
        cmp  hm_revealed[bx], 0
        je   hm_d_wput
        mov  dl, [bx+si]
hm_d_wput:
        call PRINT_CHAR
        mov  dl, ' '
        call PRINT_CHAR
        inc  bx
        loop hm_d_word

        ; Lives + hearts
        mov  dh, 6
        mov  dl, 30
        mov  si, OFFSET hm_lbl_lives
        call PRINT_STR_AT
        mov  al, hm_MAX_WRONG
        sub  al, hm_wrong
        xor  ah, ah
        call PRINT_NUM
        mov  dl, ' '
        call PRINT_CHAR
        mov  cx, ax
        jcxz hm_d_lives_done
hm_d_heart:
        mov  dl, 03h                ; CP437 heart
        call PRINT_CHAR
        loop hm_d_heart
hm_d_lives_done:

        ; Wrong counter
        mov  dh, 8
        mov  dl, 30
        mov  si, OFFSET hm_lbl_wrong
        call PRINT_STR_AT
        mov  al, hm_wrong
        xor  ah, ah
        call PRINT_NUM
        mov  dx, OFFSET hm_of_six
        call PRINT_STR

        ; Guessed letters
        mov  dh, 10
        mov  dl, 30
        mov  si, OFFSET hm_lbl_guess
        call PRINT_STR_AT
        xor  bx, bx
hm_d_gl:
        cmp  hm_guessed[bx], 0
        je   hm_d_gl_next
        mov  dl, bl
        add  dl, 'A'
        call PRINT_CHAR
        mov  dl, ' '
        call PRINT_CHAR
hm_d_gl_next:
        inc  bx
        cmp  bx, 26
        jb   hm_d_gl

        ; Status message
        cmp  hm_msg, 0
        je   hm_d_nomsg
        mov  dh, 14
        mov  dl, 12
        mov  si, hm_msg
        call PRINT_STR_AT
hm_d_nomsg:

        ; Hide prompt once the round is won or lost
        mov  al, hm_found
        cmp  al, hm_word_len
        je   hm_d_noprompt
        cmp  hm_wrong, hm_MAX_WRONG
        jae  hm_d_noprompt
        mov  dh, 16
        mov  dl, 12
        mov  si, OFFSET hm_prompt
        call PRINT_STR_AT
hm_d_noprompt:

        pop  si
        pop  dx
        pop  cx
        pop  bx
        pop  ax
        ret
HM_DRAW ENDP
