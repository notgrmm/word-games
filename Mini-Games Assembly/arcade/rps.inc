; RPS.INC - Game 3: RPS Minus One / Hana Bbaegi (included by main.asm)
; Signs: 1 = Rock, 2 = Paper, 3 = Scissors

rps_ROCK        EQU 1
rps_PAPER       EQU 2
rps_SCISSORS    EQU 3

.DATA
rps_p_left    db 0
rps_p_right   db 0
rps_c_left    db 0
rps_c_right   db 0
rps_p_keep    db 0                  ; 0 = left, 1 = right
rps_c_keep    db 0
rps_p_final   db 0
rps_c_final   db 0
rps_round     dw 0
rps_p_wins    dw 0
rps_c_wins    dw 0
rps_ties      dw 0

; ASCII hand art (3 lines x 8 chars per sign)
rps_a_r1  db '   __   $'
rps_a_r2  db ' _(  )_ $'
rps_a_r3  db '(______)$'
rps_a_p1  db ' ______ $'
rps_a_p2  db '|~~~~~~|$'
rps_a_p3  db '|______|$'
rps_a_s1  db '  \  /  $'
rps_a_s2  db '   \/   $'
rps_a_s3  db '  O  O  $'
rps_art   dw rps_a_r1, rps_a_r2, rps_a_r3
          dw rps_a_p1, rps_a_p2, rps_a_p3
          dw rps_a_s1, rps_a_s2, rps_a_s3

rps_n_rock  db '  ROCK  $'
rps_n_paper db ' PAPER  $'
rps_n_sciss db 'SCISSORS$'
rps_names   dw rps_n_rock, rps_n_paper, rps_n_sciss

rps_box_edge db '+--------+$'
rps_bar      db '|$'

rps_s_title  db '==========  RPS: MINUS ONE  ~  Gawi Bawi Bo, Hana Bbaegi!  ==========$'
rps_s_round  db 'Round: $'
rps_s_you    db '    You: $'
rps_s_cpu    db '    CPU: $'
rps_s_ties   db '    Ties: $'
rps_s_ph1    db 'PHASE 1 - GAWI BAWI BO!  Pick a sign for EACH hand.$'
rps_s_keys   db '1 = Rock     2 = Paper     3 = Scissors        (ESC = menu)$'
rps_s_left   db 'Your LEFT  hand (1-3): $'
rps_s_right  db 'Your RIGHT hand (1-3): $'
rps_s_gawi   db 'Gawi... $'
rps_s_bawi   db 'Bawi... $'
rps_s_bo     db 'BO!!$'
rps_s_ph2    db 'PHASE 2 - REVEAL!$'
rps_c_pl     db 'YOUR LEFT$'
rps_c_pr     db 'YOUR RIGHT$'
rps_c_cl     db 'CPU LEFT$'
rps_c_cr     db 'CPU RIGHT$'
rps_s_vs     db 'VS$'
rps_s_out    db 'X  OUT  X$'
rps_s_ph3    db 'PHASE 3 - HANA BBAEGI! Keep which hand?  [L]eft / [R]ight : $'
rps_s_lft    db 'LEFT$'
rps_s_rgt    db 'RIGHT$'
rps_s_ckeep1 db 'CPU keeps its $'
rps_s_ckeep2 db ' hand and pulls the other one back.$'
rps_s_ph4    db 'PHASE 4 - SHOWDOWN!$'
rps_c_you    db 'YOU$'
rps_c_cpu    db 'CPU$'
rps_s_tie    db 'TIE! Rematch with two hands!$'
rps_s_win    db '*** YOU WIN this round! ***$'
rps_s_lose   db '*** CPU WINS this round! ***$'
rps_s_rematch db 'Press any key for the rematch (ESC = menu)...$'
rps_s_again  db '[R] Play again      [ESC/other] Main menu$'

.CODE

; Main RPS: Minus One game procedure
RPS_GAME PROC
        push ax
        push bx
        push cx
        push dx
        push si
        push di

        mov  rps_round, 0
        mov  rps_p_wins, 0
        mov  rps_c_wins, 0
        mov  rps_ties, 0

rps_new_round:
        inc  rps_round
        mov  rps_p_left, 0
        mov  rps_p_right, 0
        mov  rps_c_left, 0
        mov  rps_c_right, 0
        mov  rps_p_keep, 0
        mov  rps_c_keep, 0
        mov  rps_p_final, 0
        mov  rps_c_final, 0

        ; Phase 1: Pick two hands
        call RPS_HEADER
        mov  dh, 4
        mov  dl, 4
        mov  si, OFFSET rps_s_ph1
        call PRINT_STR_AT
        mov  dh, 6
        mov  si, OFFSET rps_s_keys
        call PRINT_STR_AT

        mov  dh, 9
        mov  si, OFFSET rps_s_left
        call PRINT_STR_AT
        call RPS_READ_SIGN
        cmp  al, 0
        jne  rps_got_left
        jmp  rps_exit
rps_got_left:
        mov  rps_p_left, al

        mov  dh, 11
        mov  dl, 4
        mov  si, OFFSET rps_s_right
        call PRINT_STR_AT
        call RPS_READ_SIGN
        cmp  al, 0
        jne  rps_got_right
        jmp  rps_exit
rps_got_right:
        mov  rps_p_right, al

        mov  bl, 3                  ; CPU chooses both hands randomly
        call GET_RANDOM
        inc  al
        mov  rps_c_left, al
        call GET_RANDOM
        inc  al
        mov  rps_c_right, al

        ; "Gawi... Bawi... BO!!" animation (~1 sec delay per word)
        mov  dh, 14
        mov  dl, 4
        mov  si, OFFSET rps_s_gawi
        call PRINT_STR_AT
        mov  cx, 18
        call DELAY_TICKS
        mov  dx, OFFSET rps_s_bawi
        call PRINT_STR
        call DELAY_TICKS
        mov  dx, OFFSET rps_s_bo
        call PRINT_STR
        call DELAY_TICKS
        call FLUSH_KEYS             ; drop keys pressed during animation

        ; Phase 2: Reveal both hands
        call RPS_HEADER
        mov  dh, 3
        mov  dl, 31
        mov  si, OFFSET rps_s_ph2
        call PRINT_STR_AT

        mov  dh, 4
        mov  dl, 4
        mov  si, OFFSET rps_c_pl
        call PRINT_STR_AT
        mov  dl, 18
        mov  si, OFFSET rps_c_pr
        call PRINT_STR_AT
        mov  dl, 53
        mov  si, OFFSET rps_c_cl
        call PRINT_STR_AT
        mov  dl, 66
        mov  si, OFFSET rps_c_cr
        call PRINT_STR_AT

        mov  dh, 5
        mov  dl, 4
        mov  al, rps_p_left
        call RPS_DRAW_HAND
        mov  dl, 18
        mov  al, rps_p_right
        call RPS_DRAW_HAND
        mov  dl, 52
        mov  al, rps_c_left
        call RPS_DRAW_HAND
        mov  dl, 66
        mov  al, rps_c_right
        call RPS_DRAW_HAND

        mov  dh, 7
        mov  dl, 38
        mov  si, OFFSET rps_s_vs
        call PRINT_STR_AT

        ; Phase 3: Minus One (keep Left or Right)
        mov  dh, 12
        mov  dl, 4
        mov  si, OFFSET rps_s_ph3
        call PRINT_STR_AT
        call RPS_READ_LR
        cmp  al, 0FFh
        jne  rps_got_keep
        jmp  rps_exit
rps_got_keep:
        mov  rps_p_keep, al
        mov  bl, rps_p_left
        cmp  al, 0
        je   rps_p_set
        mov  bl, rps_p_right
rps_p_set:
        mov  rps_p_final, bl

        mov  bl, 2                  ; CPU keeps a random hand
        call GET_RANDOM
        mov  rps_c_keep, al
        mov  bl, rps_c_left
        cmp  al, 0
        je   rps_c_set
        mov  bl, rps_c_right
rps_c_set:
        mov  rps_c_final, bl

        ; Mark eliminated hands under their boxes
        mov  dh, 11
        mov  si, OFFSET rps_s_out
        mov  dl, 18
        cmp  rps_p_keep, 0
        je   rps_mark_p
        mov  dl, 4
rps_mark_p:
        call PRINT_STR_AT
        mov  dl, 66
        cmp  rps_c_keep, 0
        je   rps_mark_c
        mov  dl, 52
rps_mark_c:
        call PRINT_STR_AT

        mov  dh, 13
        mov  dl, 4
        mov  si, OFFSET rps_s_ckeep1
        call PRINT_STR_AT
        mov  dx, OFFSET rps_s_lft
        cmp  rps_c_keep, 0
        je   rps_ck_print
        mov  dx, OFFSET rps_s_rgt
rps_ck_print:
        call PRINT_STR
        mov  dx, OFFSET rps_s_ckeep2
        call PRINT_STR

        ; Phase 4: Showdown
        mov  dh, 14
        mov  dl, 30
        mov  si, OFFSET rps_s_ph4
        call PRINT_STR_AT
        mov  dh, 15
        mov  dl, 26
        mov  si, OFFSET rps_c_you
        call PRINT_STR_AT
        mov  dl, 52
        mov  si, OFFSET rps_c_cpu
        call PRINT_STR_AT

        mov  dh, 16
        mov  dl, 22
        mov  al, rps_p_final
        call RPS_DRAW_HAND
        mov  dl, 48
        mov  al, rps_c_final
        call RPS_DRAW_HAND
        mov  dh, 18
        mov  dl, 38
        mov  si, OFFSET rps_s_vs
        call PRINT_STR_AT

        ; Result = (player - cpu + 3) mod 3: 0 tie, 1 player win, 2 CPU win
        mov  al, rps_p_final
        sub  al, rps_c_final
        add  al, 3
        cmp  al, 3
        jb   rps_have_res
        sub  al, 3
rps_have_res:
        cmp  al, 0
        je   rps_tie
        cmp  al, 1
        je   rps_win
        jmp  SHORT rps_lose

rps_tie:
        inc  rps_ties
        call RPS_SCORE
        mov  dh, 22
        mov  dl, 26
        mov  si, OFFSET rps_s_tie
        call PRINT_STR_AT
        mov  dh, 23
        mov  dl, 17
        mov  si, OFFSET rps_s_rematch
        call PRINT_STR_AT
        call READ_KEY_UPPER
        cmp  al, 1Bh
        je   rps_exit
        jmp  rps_new_round

rps_win:
        inc  rps_p_wins
        mov  si, OFFSET rps_s_win
        jmp  SHORT rps_result
rps_lose:
        inc  rps_c_wins
        mov  si, OFFSET rps_s_lose

rps_result:
        call RPS_SCORE              ; preserves SI
        mov  dh, 22
        mov  dl, 26
        call PRINT_STR_AT
        mov  dh, 23
        mov  dl, 19
        mov  si, OFFSET rps_s_again
        call PRINT_STR_AT
        call READ_KEY_UPPER
        cmp  al, 'R'
        jne  rps_exit
        jmp  rps_new_round

rps_exit:
        pop  di
        pop  si
        pop  dx
        pop  cx
        pop  bx
        pop  ax
        ret
RPS_GAME ENDP

; Clear screen and draw title + scoreboard
RPS_HEADER PROC
        push dx
        push si
        call CLEAR_SCREEN
        mov  dh, 0
        mov  dl, 5
        mov  si, OFFSET rps_s_title
        call PRINT_STR_AT
        call RPS_SCORE
        pop  si
        pop  dx
        ret
RPS_HEADER ENDP

; Print Round / You / CPU / Ties on row 1
RPS_SCORE PROC
        push ax
        push dx
        push si
        mov  dh, 1
        mov  dl, 14
        mov  si, OFFSET rps_s_round
        call PRINT_STR_AT
        mov  ax, rps_round
        call PRINT_NUM
        mov  dx, OFFSET rps_s_you
        call PRINT_STR
        mov  ax, rps_p_wins
        call PRINT_NUM
        mov  dx, OFFSET rps_s_cpu
        call PRINT_STR
        mov  ax, rps_c_wins
        call PRINT_NUM
        mov  dx, OFFSET rps_s_ties
        call PRINT_STR
        mov  ax, rps_ties
        call PRINT_NUM
        pop  si
        pop  dx
        pop  ax
        ret
RPS_SCORE ENDP

; Draw 10x6 ASCII art box for sign AL (1..3) at row DH, col DL
RPS_DRAW_HAND PROC
        push ax
        push bx
        push cx
        push dx
        push si

        dec  al
        xor  ah, ah
        mov  cx, ax                 ; save sign index for name label
        mov  bl, 3
        mul  bl
        shl  ax, 1
        mov  bx, ax                 ; offset into rps_art

        mov  si, OFFSET rps_box_edge
        call PRINT_STR_AT
        inc  dh

        push cx
        mov  cx, 3
rps_dh_line:
        mov  si, OFFSET rps_bar
        call PRINT_STR_AT
        push dx
        mov  dx, rps_art[bx]
        call PRINT_STR
        mov  dx, OFFSET rps_bar
        call PRINT_STR
        pop  dx
        add  bx, 2
        inc  dh
        loop rps_dh_line
        pop  cx

        mov  si, OFFSET rps_bar
        call PRINT_STR_AT
        push dx
        mov  bx, cx
        shl  bx, 1
        mov  dx, rps_names[bx]
        call PRINT_STR
        mov  dx, OFFSET rps_bar
        call PRINT_STR
        pop  dx
        inc  dh

        mov  si, OFFSET rps_box_edge
        call PRINT_STR_AT

        pop  si
        pop  dx
        pop  cx
        pop  bx
        pop  ax
        ret
RPS_DRAW_HAND ENDP

; Read '1'..'3' (or ESC) and echo sign name -> OUT AL = 1..3 (0 = ESC)
RPS_READ_SIGN PROC
        push bx
        push dx
rps_rs_loop:
        call READ_KEY_UPPER
        cmp  al, 1Bh
        je   rps_rs_esc
        cmp  al, '1'
        jb   rps_rs_loop
        cmp  al, '3'
        ja   rps_rs_loop
        sub  al, '0'
        mov  bl, al
        dec  bl
        xor  bh, bh
        shl  bx, 1
        mov  dx, rps_names[bx]
        call PRINT_STR
        jmp  SHORT rps_rs_done
rps_rs_esc:
        xor  al, al
rps_rs_done:
        pop  dx
        pop  bx
        ret
RPS_READ_SIGN ENDP

; Read 'L'/'R' (or ESC) and echo choice -> OUT AL = 0 left, 1 right, 0FFh ESC
RPS_READ_LR PROC
        push dx
rps_lr_loop:
        call READ_KEY_UPPER
        cmp  al, 1Bh
        je   rps_lr_esc
        cmp  al, 'L'
        je   rps_lr_left
        cmp  al, 'R'
        jne  rps_lr_loop
        mov  dx, OFFSET rps_s_rgt
        call PRINT_STR
        mov  al, 1
        jmp  SHORT rps_lr_done
rps_lr_left:
        mov  dx, OFFSET rps_s_lft
        call PRINT_STR
        xor  al, al
        jmp  SHORT rps_lr_done
rps_lr_esc:
        mov  al, 0FFh
rps_lr_done:
        pop  dx
        ret
RPS_READ_LR ENDP
