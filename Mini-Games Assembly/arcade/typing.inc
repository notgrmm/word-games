; TYPING.INC - Game 2: Typing Byte, PvZ-style typing defense (included by main.asm)
; Zombie types: 0 Normal [WORD], 1 Armored {K}[WORD], 2 Fast >>[WORD]

tb_LANES        EQU 5
tb_SPAWN_X      EQU 65
tb_BRAIN_X      EQU 7               ; reaching col 7 eats one brain
tb_START_LIVES  EQU 3
tb_START_DELAY  EQU 14              ; initial ticks between spawns
tb_MIN_DELAY    EQU 6               ; fastest spawn rate
tb_NUM_WORDS    EQU 20

; Color attributes (bg*16 + fg)
tb_C_HUD        EQU 1Fh
tb_C_TEXT       EQU 07h
tb_C_VALUE      EQU 0Eh
tb_C_HINT       EQU 0Bh
tb_C_DIM        EQU 08h
tb_C_SEL        EQU 0Eh
tb_C_BRAIN      EQU 0Dh
tb_C_FENCE      EQU 06h
tb_C_ZOMBIE     EQU 0Ah
tb_C_FAST       EQU 0Ch
tb_C_ARMOR      EQU 1Fh
tb_C_LETTER     EQU 0Fh
tb_C_NEXT       EQU 0Eh
tb_C_HEART      EQU 0Ch
tb_C_OVER       EQU 4Fh

.DATA
tb_w00  db 'BYTE$'
tb_w01  db 'CODE$'
tb_w02  db 'LOOP$'
tb_w03  db 'STACK$'
tb_w04  db 'PUSH$'
tb_w05  db 'CALL$'
tb_w06  db 'JUMP$'
tb_w07  db 'DATA$'
tb_w08  db 'HEAP$'
tb_w09  db 'FLAG$'
tb_w10  db 'PORT$'
tb_w11  db 'BIOS$'
tb_w12  db 'CACHE$'
tb_w13  db 'ARRAY$'
tb_w14  db 'QUEUE$'
tb_w15  db 'VECTOR$'
tb_w16  db 'OFFSET$'
tb_w17  db 'SEGMENT$'
tb_w18  db 'OPCODE$'
tb_w19  db 'MACRO$'
tb_words dw tb_w00, tb_w01, tb_w02, tb_w03, tb_w04
         dw tb_w05, tb_w06, tb_w07, tb_w08, tb_w09
         dw tb_w10, tb_w11, tb_w12, tb_w13, tb_w14
         dw tb_w15, tb_w16, tb_w17, tb_w18, tb_w19

tb_lane_row  db 5, 8, 11, 14, 17
tb_points    db 10, 20, 15          ; normal, armored, fast

; Per-lane zombie state (max 1 zombie per lane)
tb_active    db tb_LANES dup(0)
tb_x         db tb_LANES dup(0)
tb_type      db tb_LANES dup(0)
tb_armor     db tb_LANES dup(0)     ; armor letter, 0 = broken/none
tb_word_ptr  dw tb_LANES dup(0)
tb_char_idx  db tb_LANES dup(0)
tb_tick_cnt  db tb_LANES dup(0)

tb_score       dw 0
tb_kills       dw 0
tb_lives       db 0
tb_sel         db 0
tb_speed       db 0                 ; BIOS ticks per game tick
tb_bios_cnt    db 0
tb_spawn_cnt   db 0
tb_spawn_delay db 0
tb_last_tick   dw 0
tb_dirty       db 0                 ; 1 = redraw needed
tb_quit        db 0
tb_msg         dw 0
tb_msg_attr    db 0

tb_s_title   db ' TYPING BYTE  -  Defend the Brain from the Code Zombies! $'
tb_s_score   db 'SCORE: $'
tb_s_brains  db 'BRAINS: $'
tb_s_kills   db 'KILLS: $'
tb_s_hint    db 'UP/DOWN: Switch Lane | TYPE: Attack | ESC: Menu$'
tb_s_legend  db 'Normal [WORD]   Armored {K}[WORD] (type K first)   Fast >>[WORD]$'
tb_s_brain   db '(@)$'
tb_m_start   db 'Zombies incoming! Pick a lane and type their words!$'
tb_m_empty   db 'No zombie in this lane - switch lanes with UP/DOWN.$'
tb_m_miss    db 'Miss! Wrong letter.$'
tb_m_hit     db 'Hit!$'
tb_m_armor   db 'CLANG! Armor broken - now type the word!$'
tb_m_kill    db 'SPLAT! Zombie destroyed!$'
tb_m_eaten   db 'ARGH! A zombie ate one of your brains!$'
tb_o_title   db 'G A M E   O V E R$'
tb_o_sub     db 'The zombies ate all your brains!$'
tb_o_score   db 'Final score: $'
tb_o_keys    db '[R] Retry     [ESC/other] Menu$'

.CODE

; Main Typing Byte real-time game loop
TYPING_GAME PROC
        push ax
        push bx
        push cx
        push dx
        push si
        push di

tb_restart:
        call TB_RESET
        call CLEAR_SCREEN
        call HIDE_CURSOR
        call FLUSH_KEYS
        mov  ah, 00h
        int  1Ah
        mov  tb_last_tick, dx

tb_main_loop:
        ; Non-blocking keyboard poll
        mov  ah, 01h
        int  16h
        jz   tb_ml_timer
        mov  ah, 00h
        int  16h
        call TB_HANDLE_KEY
        cmp  tb_quit, 0
        je   tb_ml_timer
        jmp  SHORT tb_leave

        ; BIOS timer pacing (18.2 Hz)
tb_ml_timer:
        mov  ah, 00h
        int  1Ah
        cmp  dx, tb_last_tick
        je   tb_ml_draw
        mov  tb_last_tick, dx
        inc  tb_bios_cnt
        mov  al, tb_bios_cnt
        cmp  al, tb_speed
        jb   tb_ml_draw
        mov  tb_bios_cnt, 0
        call TB_GAME_TICK
        cmp  tb_lives, 0
        jne  tb_ml_draw
        jmp  SHORT tb_gameover

        ; Redraw only when state changed
tb_ml_draw:
        cmp  tb_dirty, 0
        je   tb_ml_next
        call TB_DRAW_ALL
        mov  tb_dirty, 0
tb_ml_next:
        jmp  tb_main_loop

tb_gameover:
        call TB_DRAW_ALL
        call TB_GAME_OVER
        cmp  al, 1
        jne  tb_leave
        jmp  tb_restart

tb_leave:
        call SHOW_CURSOR
        call FLUSH_KEYS
        pop  di
        pop  si
        pop  dx
        pop  cx
        pop  bx
        pop  ax
        ret
TYPING_GAME ENDP

; Reset all lanes, score, lives, and speed
TB_RESET PROC
        push bx
        xor  bx, bx
tb_rs_loop:
        mov  tb_active[bx], 0
        mov  tb_x[bx], 0
        mov  tb_type[bx], 0
        mov  tb_armor[bx], 0
        mov  tb_char_idx[bx], 0
        mov  tb_tick_cnt[bx], 0
        inc  bx
        cmp  bx, tb_LANES
        jb   tb_rs_loop
        xor  bx, bx
tb_rs_ptr:
        mov  tb_word_ptr[bx], 0
        add  bx, 2
        cmp  bx, tb_LANES*2
        jb   tb_rs_ptr

        mov  tb_score, 0
        mov  tb_kills, 0
        mov  tb_lives, tb_START_LIVES
        mov  tb_sel, 2
        mov  tb_speed, 3
        mov  tb_bios_cnt, 0
        mov  tb_spawn_delay, tb_START_DELAY
        mov  tb_spawn_cnt, tb_START_DELAY-3     ; spawn first zombie quickly
        mov  tb_quit, 0
        mov  tb_dirty, 1
        mov  tb_msg, OFFSET tb_m_start
        mov  tb_msg_attr, tb_C_HINT
        pop  bx
        ret
TB_RESET ENDP

; Dispatch keystroke: AL = ASCII, AH = scan code
TB_HANDLE_KEY PROC
        cmp  al, 1Bh
        jne  tb_hk_not_esc
        mov  tb_quit, 1
        ret
tb_hk_not_esc:
        cmp  al, 0
        je   tb_hk_ext
        cmp  al, 0E0h
        je   tb_hk_ext
        call TB_KEY_LETTER
        ret
tb_hk_ext:
        call TB_KEY_ARROW
        ret
TB_HANDLE_KEY ENDP

; Move lane selector on Up (48h) / Down (50h)
TB_KEY_ARROW PROC
        cmp  ah, 48h
        jne  tb_ka_down
        cmp  tb_sel, 0
        je   tb_ka_done
        dec  tb_sel
        mov  tb_dirty, 1
        ret
tb_ka_down:
        cmp  ah, 50h
        jne  tb_ka_done
        cmp  tb_sel, tb_LANES-1
        jae  tb_ka_done
        inc  tb_sel
        mov  tb_dirty, 1
tb_ka_done:
        ret
TB_KEY_ARROW ENDP

; Attack zombie in active lane with letter AL
TB_KEY_LETTER PROC
        push ax
        push bx
        push cx
        push si

        cmp  al, 'a'
        jb   tb_kl_upper
        cmp  al, 'z'
        ja   tb_kl_ignore
        sub  al, 20h
tb_kl_upper:
        cmp  al, 'A'
        jb   tb_kl_ignore
        cmp  al, 'Z'
        jbe  tb_kl_letter
tb_kl_ignore:                       ; near trampoline keeps conditional jumps in range
        jmp  tb_kl_done

tb_kl_letter:
        mov  tb_dirty, 1
        mov  bl, tb_sel
        xor  bh, bh
        cmp  tb_active[bx], 0
        jne  tb_kl_target
        mov  tb_msg, OFFSET tb_m_empty
        mov  tb_msg_attr, tb_C_HINT
        jmp  SHORT tb_kl_done

tb_kl_target:
        mov  cl, tb_armor[bx]
        cmp  cl, 0
        je   tb_kl_word
        ; Break armor letter first before matching word
        cmp  al, cl
        jne  tb_kl_miss
        mov  tb_armor[bx], 0
        add  tb_score, 5
        cmp  tb_score, 150
        jb   tb_kl_armor_msg
        mov  tb_speed, 2
tb_kl_armor_msg:
        mov  tb_msg, OFFSET tb_m_armor
        mov  tb_msg_attr, tb_C_HINT
        jmp  SHORT tb_kl_done

tb_kl_word:
        mov  si, bx
        shl  si, 1
        mov  si, tb_word_ptr[si]
        mov  cl, tb_char_idx[bx]
        xor  ch, ch
        add  si, cx
        cmp  al, [si]
        jne  tb_kl_miss
        inc  tb_char_idx[bx]
        cmp  BYTE PTR [si+1], '$'
        jne  tb_kl_hit
        call TB_KILL
        jmp  SHORT tb_kl_done
tb_kl_hit:
        mov  tb_msg, OFFSET tb_m_hit
        mov  tb_msg_attr, tb_C_ZOMBIE
        jmp  SHORT tb_kl_done

tb_kl_miss:
        mov  tb_msg, OFFSET tb_m_miss
        mov  tb_msg_attr, tb_C_FAST

tb_kl_done:
        pop  si
        pop  cx
        pop  bx
        pop  ax
        ret
TB_KEY_LETTER ENDP

; Destroy zombie in lane BX, award points, and scale difficulty
TB_KILL PROC
        push ax
        push si
        mov  tb_active[bx], 0
        mov  al, tb_type[bx]
        xor  ah, ah
        mov  si, ax
        mov  al, tb_points[si]
        add  tb_score, ax
        inc  tb_kills

        ; Speed up spawn rate on kills, and speed up movement at score >= 150
        cmp  tb_spawn_delay, tb_MIN_DELAY
        jbe  tb_kz_speed
        dec  tb_spawn_delay
tb_kz_speed:
        cmp  tb_score, 150
        jb   tb_kz_msg
        mov  tb_speed, 2
tb_kz_msg:
        mov  tb_msg, OFFSET tb_m_kill
        mov  tb_msg_attr, tb_C_ZOMBIE
        mov  tb_dirty, 1
        pop  si
        pop  ax
        ret
TB_KILL ENDP

; Advance zombies by one game tick and spawn new ones
TB_GAME_TICK PROC
        push ax
        push bx

        xor  bx, bx
tb_gt_lane:
        cmp  tb_active[bx], 0
        je   tb_gt_next
        inc  tb_tick_cnt[bx]
        mov  al, 2                  ; normal / armored: every 2 ticks
        cmp  tb_type[bx], 2
        jne  tb_gt_thr
        mov  al, 1                  ; fast: every tick
tb_gt_thr:
        cmp  tb_tick_cnt[bx], al
        jb   tb_gt_next
        mov  tb_tick_cnt[bx], 0
        dec  tb_x[bx]
        mov  tb_dirty, 1
        cmp  tb_x[bx], tb_BRAIN_X
        ja   tb_gt_next
        call TB_BRAIN_HIT
tb_gt_next:
        inc  bx
        cmp  bx, tb_LANES
        jae  tb_gt_spawn
        jmp  tb_gt_lane

tb_gt_spawn:
        cmp  tb_lives, 0            ; don't spawn a phantom zombie on Game Over tick
        je   tb_gt_done
        inc  tb_spawn_cnt
        mov  al, tb_spawn_cnt
        cmp  al, tb_spawn_delay
        jb   tb_gt_done
        mov  tb_spawn_cnt, 0
        call TB_SPAWN
tb_gt_done:
        pop  bx
        pop  ax
        ret
TB_GAME_TICK ENDP

; Zombie reached column 7 in lane BX
TB_BRAIN_HIT PROC
        push ax
        push bx
        mov  tb_active[bx], 0
        cmp  tb_lives, 0
        je   tb_bh_msg
        dec  tb_lives
tb_bh_msg:
        mov  tb_msg, OFFSET tb_m_eaten
        mov  tb_msg_attr, tb_C_FAST
        mov  tb_dirty, 1
        mov  ax, 0E07h              ; BIOS speaker beep (avoids DOS Ctrl-C check)
        xor  bh, bh
        int  10h
        pop  bx
        pop  ax
        ret
TB_BRAIN_HIT ENDP

; Spawn a random zombie into a free lane
TB_SPAWN PROC
        push ax
        push bx
        push cx
        push si

        mov  bl, tb_LANES
        call GET_RANDOM
        xor  ah, ah
        mov  bx, ax
        mov  cx, tb_LANES
tb_sp_find:
        cmp  tb_active[bx], 0
        je   tb_sp_found
        inc  bx
        cmp  bx, tb_LANES
        jb   tb_sp_wrap
        xor  bx, bx
tb_sp_wrap:
        loop tb_sp_find
        jmp  SHORT tb_sp_done

tb_sp_found:
        mov  tb_active[bx], 1
        mov  tb_x[bx], tb_SPAWN_X
        mov  tb_char_idx[bx], 0
        mov  tb_tick_cnt[bx], 0
        mov  tb_armor[bx], 0

        push bx
        mov  bl, 3
        call GET_RANDOM
        pop  bx
        mov  tb_type[bx], al
        cmp  al, 1                  ; armored gets a random A-Z letter
        jne  tb_sp_word
        push bx
        mov  bl, 26
        call GET_RANDOM
        pop  bx
        add  al, 'A'
        mov  tb_armor[bx], al

tb_sp_word:
        push bx
        mov  bl, tb_NUM_WORDS
        call GET_RANDOM
        pop  bx
        xor  ah, ah
        shl  ax, 1
        mov  si, ax
        mov  ax, tb_words[si]
        mov  si, bx
        shl  si, 1
        mov  tb_word_ptr[si], ax
        mov  tb_dirty, 1

tb_sp_done:
        pop  si
        pop  cx
        pop  bx
        pop  ax
        ret
TB_SPAWN ENDP

; Redraw HUD, all 5 lanes, and bottom status/legend
TB_DRAW_ALL PROC
        push bx
        call TB_DRAW_HUD
        xor  bx, bx
tb_da_loop:
        call TB_DRAW_LANE
        inc  bx
        cmp  bx, tb_LANES
        jb   tb_da_loop
        call TB_DRAW_STATUS
        pop  bx
        ret
TB_DRAW_ALL ENDP

; Draw top HUD (title, score, brains, kills, controls)
TB_DRAW_HUD PROC
        push ax
        push bx
        push cx
        push dx
        push si

        mov  dh, 0
        mov  al, ' '
        mov  ah, tb_C_HUD
        call VID_FILL_ROW
        mov  dl, 11
        mov  si, OFFSET tb_s_title
        call VID_PUTS

        mov  dh, 1
        mov  al, ' '
        mov  ah, tb_C_TEXT
        call VID_FILL_ROW
        mov  dl, 2
        mov  si, OFFSET tb_s_score
        call VID_PUTS
        mov  ax, tb_score
        mov  bl, tb_C_VALUE
        call VID_PRINT_NUM

        mov  ah, tb_C_TEXT
        mov  dl, 24
        mov  si, OFFSET tb_s_brains
        call VID_PUTS
        mov  cl, tb_lives
        xor  ch, ch
        jcxz tb_hud_noheart
        mov  al, 03h
        mov  ah, tb_C_HEART
tb_hud_heart:
        call VID_PUTC
        inc  dl
        mov  al, ' '
        call VID_PUTC
        inc  dl
        mov  al, 03h
        loop tb_hud_heart
tb_hud_noheart:

        mov  ah, tb_C_TEXT
        mov  dl, 46
        mov  si, OFFSET tb_s_kills
        call VID_PUTS
        mov  ax, tb_kills
        mov  bl, tb_C_VALUE
        call VID_PRINT_NUM

        mov  dh, 2
        mov  al, ' '
        mov  ah, tb_C_HINT
        call VID_FILL_ROW
        mov  dl, 16
        mov  si, OFFSET tb_s_hint
        call VID_PUTS

        mov  dh, 3
        mov  al, 0CDh               ; double-line separator
        mov  ah, tb_C_DIM
        call VID_FILL_ROW

        pop  si
        pop  dx
        pop  cx
        pop  bx
        pop  ax
        ret
TB_DRAW_HUD ENDP

; Draw lane BX (selector, brain, fence, track, zombie)
TB_DRAW_LANE PROC
        push ax
        push cx
        push dx
        push si

        mov  dh, tb_lane_row[bx]

        mov  al, ' '
        mov  ah, tb_C_TEXT
        call VID_FILL_ROW
        mov  dl, 8
        mov  al, 0FAh
        mov  ah, tb_C_DIM
tb_dl_track:
        call VID_PUTC
        inc  dl
        cmp  dl, 80
        jb   tb_dl_track

        ; Selector arrow ">>>" on active lane
        cmp  bl, tb_sel
        jne  tb_dl_brain
        mov  dl, 1
        mov  al, '>'
        mov  ah, tb_C_SEL
        call VID_PUTC
        inc  dl
        call VID_PUTC
        inc  dl
        call VID_PUTC

tb_dl_brain:
        mov  dl, 4
        mov  ah, tb_C_BRAIN
        mov  si, OFFSET tb_s_brain
        call VID_PUTS
        mov  dl, tb_BRAIN_X
        mov  al, 0B3h               ; fence vertical bar
        mov  ah, tb_C_FENCE
        call VID_PUTC

        cmp  tb_active[bx], 0
        jne  tb_dl_zombie
        jmp  tb_dl_done

tb_dl_zombie:
        mov  dl, tb_x[bx]
        cmp  tb_type[bx], 2         ; fast prefix ">>"
        jne  tb_dl_armor
        mov  al, '>'
        mov  ah, tb_C_FAST
        call VID_PUTC
        inc  dl
        call VID_PUTC
        inc  dl

tb_dl_armor:
        cmp  tb_armor[bx], 0        ; armor prefix "{K}"
        je   tb_dl_body
        mov  ah, tb_C_ARMOR
        mov  al, '{'
        call VID_PUTC
        inc  dl
        mov  al, tb_armor[bx]
        call VID_PUTC
        inc  dl
        mov  al, '}'
        call VID_PUTC
        inc  dl

tb_dl_body:
        mov  al, '['
        mov  ah, tb_C_ZOMBIE
        cmp  tb_type[bx], 2
        jne  tb_dl_open
        mov  ah, tb_C_FAST
tb_dl_open:
        call VID_PUTC
        inc  dl

        mov  si, bx
        shl  si, 1
        mov  si, tb_word_ptr[si]
        mov  cl, tb_char_idx[bx]
        xor  ch, ch
tb_dl_word:
        mov  al, [si]
        cmp  al, '$'
        je   tb_dl_close
        cmp  ch, cl
        jae  tb_dl_untyped
        mov  al, '*'                ; mask typed letters
        mov  ah, tb_C_DIM
        jmp  SHORT tb_dl_wput
tb_dl_untyped:
        mov  ah, tb_C_LETTER
        jne  tb_dl_wput             ; highlight next letter if armor cleared
        cmp  tb_armor[bx], 0
        jne  tb_dl_wput
        mov  ah, tb_C_NEXT
tb_dl_wput:
        call VID_PUTC
        inc  dl
        inc  si
        inc  ch
        jmp  tb_dl_word

tb_dl_close:
        mov  al, ']'
        mov  ah, tb_C_ZOMBIE
        cmp  tb_type[bx], 2
        jne  tb_dl_cput
        mov  ah, tb_C_FAST
tb_dl_cput:
        call VID_PUTC

tb_dl_done:
        pop  si
        pop  dx
        pop  cx
        pop  ax
        ret
TB_DRAW_LANE ENDP

; Draw bottom separator, status message, and legend
TB_DRAW_STATUS PROC
        push ax
        push dx
        push si

        mov  dh, 19
        mov  al, 0C4h
        mov  ah, tb_C_DIM
        call VID_FILL_ROW

        mov  dh, 21
        mov  al, ' '
        mov  ah, tb_C_TEXT
        call VID_FILL_ROW
        cmp  tb_msg, 0
        je   tb_ds_legend
        mov  dl, 4
        mov  ah, tb_msg_attr
        mov  si, tb_msg
        call VID_PUTS

tb_ds_legend:
        mov  dh, 23
        mov  dl, 7
        mov  ah, tb_C_DIM
        mov  si, OFFSET tb_s_legend
        call VID_PUTS

        pop  si
        pop  dx
        pop  ax
        ret
TB_DRAW_STATUS ENDP

; Draw Game Over dialog -> OUT AL = 1 retry, 0 menu
TB_GAME_OVER PROC
        push bx
        push cx
        push dx
        push si

        ; Red dialog box (rows 8..15, cols 20..59)
        mov  dh, 8
tb_go_row:
        mov  dl, 20
tb_go_col:
        mov  al, ' '
        mov  ah, tb_C_OVER
        call VID_PUTC
        inc  dl
        cmp  dl, 60
        jb   tb_go_col
        inc  dh
        cmp  dh, 16
        jb   tb_go_row

        mov  ah, tb_C_OVER
        mov  dh, 9
        mov  dl, 31
        mov  si, OFFSET tb_o_title
        call VID_PUTS
        mov  dh, 11
        mov  dl, 24
        mov  si, OFFSET tb_o_sub
        call VID_PUTS
        mov  dh, 12
        mov  dl, 32
        mov  si, OFFSET tb_o_score
        call VID_PUTS
        mov  ax, tb_score
        mov  bl, tb_C_OVER
        call VID_PRINT_NUM
        mov  dh, 14
        mov  dl, 25
        mov  ah, tb_C_OVER
        mov  si, OFFSET tb_o_keys
        call VID_PUTS

        mov  cx, 18                 ; 1s delay so frantic typing doesn't skip
        call DELAY_TICKS
        call FLUSH_KEYS
        mov  ah, 00h
        int  16h
        xor  ah, ah
        cmp  al, 'R'
        je   tb_go_retry
        cmp  al, 'r'
        je   tb_go_retry
        xor  al, al
        jmp  SHORT tb_go_done
tb_go_retry:
        mov  al, 1
tb_go_done:
        pop  si
        pop  dx
        pop  cx
        pop  bx
        ret
TB_GAME_OVER ENDP
