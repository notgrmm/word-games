; MAIN.ASM - Mini-Games Assembly (8086 DOS, 80x25 text mode)
; Prefixes: mn_ = main, hm_ = hangman, tb_ = typing, rps_ = rps

.MODEL SMALL
.STACK 400h

.DATA
mn_menu_str db 13,10
            db '          +==========================================================+',13,10
            db '          |                                                          |',13,10
            db '          |        M I N I - G A M E S    A S S E M B L Y            |',13,10
            db '          |               ~ 8086 Text-Mode Arcade ~                  |',13,10
            db '          |                                                          |',13,10
            db '          +==========================================================+',13,10
            db '          |                                                          |',13,10
            db '          |     [1]  Hangman                                         |',13,10
            db '          |                                                          |',13,10
            db '          |     [2]  Typing Byte (PvZ Style)                         |',13,10
            db '          |                                                          |',13,10
            db '          |     [3]  RPS: Minus One (Hana Bbaegi)                    |',13,10
            db '          |                                                          |',13,10
            db '          |     [4]  Exit                                            |',13,10
            db '          |                                                          |',13,10
            db '          +==========================================================+',13,10
            db 13,10
            db '                         Select an option (1-4): $'

mn_bad_str  db 13,10,13,10
            db '                     Invalid choice - press 1, 2, 3 or 4.$'
mn_bye_str  db 'Thanks for playing MINI-GAMES ASSEMBLY. Goodbye!',13,10,'$'

mn_seed       dw 1234h              ; LCG random seed
mn_delay_last dw 0

.CODE

; Entry point and main menu loop
MAIN PROC
        mov  ax, @data
        mov  ds, ax
        mov  es, ax

        mov  ah, 00h                ; seed RNG from BIOS clock
        int  1Ah
        mov  mn_seed, dx

mn_menu_loop:
        call CLEAR_SCREEN
        mov  dx, OFFSET mn_menu_str
        call PRINT_STR

mn_read_key:
        mov  ah, 08h                ; no echo (avoids echoing ESC/BS/CR)
        int  21h
        cmp  al, 0                  ; discard extended scan code
        jne  mn_not_ext
        mov  ah, 08h
        int  21h
        jmp  SHORT mn_bad_choice

mn_not_ext:
        cmp  al, '1'
        jne  mn_chk2
        call HANGMAN_GAME
        jmp  mn_menu_loop
mn_chk2:
        cmp  al, '2'
        jne  mn_chk3
        call TYPING_GAME
        jmp  mn_menu_loop
mn_chk3:
        cmp  al, '3'
        jne  mn_chk4
        call RPS_GAME
        jmp  mn_menu_loop
mn_chk4:
        cmp  al, '4'
        je   mn_exit
        cmp  al, 1Bh                ; ESC also exits
        je   mn_exit

mn_bad_choice:
        mov  dx, OFFSET mn_bad_str
        call PRINT_STR
        mov  cx, 18                 ; 18 ticks ~= 1 sec
        call DELAY_TICKS
        call FLUSH_KEYS
        jmp  mn_menu_loop

mn_exit:
        call CLEAR_SCREEN
        mov  dx, OFFSET mn_bye_str
        call PRINT_STR
        mov  ax, 4C00h
        int  21h
MAIN ENDP

; --- Shared Helpers (preserve registers except documented outputs) ---

; Reset 80x25 color text mode (clears screen)
CLEAR_SCREEN PROC
        push ax
        mov  ax, 0003h
        int  10h
        pop  ax
        ret
CLEAR_SCREEN ENDP

; Move cursor: DH = row, DL = col
SET_CURSOR PROC
        push ax
        push bx
        mov  ah, 02h
        mov  bh, 0
        int  10h
        pop  bx
        pop  ax
        ret
SET_CURSOR ENDP

; Pseudo-random: IN BL = N (0 = 0..255) -> OUT AL = 0..N-1, AH = 0
GET_RANDOM PROC
        push bx
        push cx
        push dx

        mov  ah, 00h
        int  1Ah
        push dx

        mov  ax, mn_seed            ; full-period LCG: seed = seed * 25173 + 13849
        mov  cx, 25173
        mul  cx
        add  ax, 13849
        mov  mn_seed, ax

        pop  cx
        mov  al, ah                 ; high byte has better distribution
        xor  al, cl                 ; mix timer entropy without breaking LCG period
        xor  ah, ah
        cmp  bl, 0
        je   mn_rnd_done
        div  bl
        mov  al, ah
        xor  ah, ah
mn_rnd_done:
        pop  dx
        pop  cx
        pop  bx
        ret
GET_RANDOM ENDP

; Print unsigned 16-bit AX as decimal
PRINT_NUM PROC
        push ax
        push bx
        push cx
        push dx

        mov  bx, 10
        xor  cx, cx
mn_pn_div:
        xor  dx, dx
        div  bx
        push dx                     ; digits pushed in reverse order
        inc  cx
        test ax, ax
        jnz  mn_pn_div
mn_pn_out:
        pop  dx
        add  dl, '0'
        mov  ah, 02h
        int  21h
        loop mn_pn_out

        pop  dx
        pop  cx
        pop  bx
        pop  ax
        ret
PRINT_NUM ENDP

; Print '$'-terminated string at DX
PRINT_STR PROC
        push ax
        mov  ah, 09h
        int  21h
        pop  ax
        ret
PRINT_STR ENDP

; Print '$'-string SI at row DH, col DL
PRINT_STR_AT PROC
        push dx
        call SET_CURSOR
        mov  dx, si
        call PRINT_STR
        pop  dx
        ret
PRINT_STR_AT ENDP

; Print single character DL
PRINT_CHAR PROC
        push ax
        mov  ah, 02h
        int  21h
        pop  ax
        ret
PRINT_CHAR ENDP

; Blocking key read (no echo), auto-uppercase -> OUT AL (0 = extended)
READ_KEY_UPPER PROC
        mov  ah, 08h
        int  21h
        cmp  al, 0
        jne  mn_rk_case
        mov  ah, 08h                ; discard extended scan code
        int  21h
        xor  al, al
        ret
mn_rk_case:
        cmp  al, 'a'
        jb   mn_rk_done
        cmp  al, 'z'
        ja   mn_rk_done
        sub  al, 20h
mn_rk_done:
        ret
READ_KEY_UPPER ENDP

; Empty BIOS keyboard buffer
FLUSH_KEYS PROC
        push ax
mn_fk_loop:
        mov  ah, 01h
        int  16h
        jz   mn_fk_done
        mov  ah, 00h
        int  16h
        jmp  mn_fk_loop
mn_fk_done:
        pop  ax
        ret
FLUSH_KEYS ENDP

; Hide / restore text-mode cursor
HIDE_CURSOR PROC
        push ax
        push cx
        mov  ah, 01h
        mov  cx, 2000h
        int  10h
        pop  cx
        pop  ax
        ret
HIDE_CURSOR ENDP

SHOW_CURSOR PROC
        push ax
        push cx
        mov  ah, 01h
        mov  cx, 0607h
        int  10h
        pop  cx
        pop  ax
        ret
SHOW_CURSOR ENDP

; Wait CX BIOS ticks (18 ticks ~= 1 sec)
DELAY_TICKS PROC
        push ax
        push bx
        push cx
        push dx
        mov  bx, cx
        mov  ah, 00h
        int  1Ah
        mov  mn_delay_last, dx
mn_dt_loop:
        cmp  bx, 0
        je   mn_dt_done
        mov  ah, 00h
        int  1Ah
        cmp  dx, mn_delay_last
        je   mn_dt_loop
        mov  mn_delay_last, dx
        dec  bx
        jmp  mn_dt_loop
mn_dt_done:
        pop  dx
        pop  cx
        pop  bx
        pop  ax
        ret
DELAY_TICKS ENDP

; Write char AL + color AH directly to video RAM (B800h) at DH, DL
VID_PUTC PROC
        push ax
        push bx
        push di
        push es

        mov  bx, 0B800h
        mov  es, bx
        push ax
        mov  al, dh
        mov  bl, 80
        mul  bl                     ; AX = (row * 80 + col) * 2
        mov  bl, dl
        xor  bh, bh
        add  ax, bx
        shl  ax, 1
        mov  di, ax
        pop  ax
        mov  es:[di], ax

        pop  es
        pop  di
        pop  bx
        pop  ax
        ret
VID_PUTC ENDP

; Write '$'-string SI with color AH at DH, DL (returns DL after string)
VID_PUTS PROC
        push ax
        push si
mn_vp_loop:
        mov  al, [si]
        cmp  al, '$'
        je   mn_vp_done
        call VID_PUTC
        inc  dl
        inc  si
        jmp  mn_vp_loop
mn_vp_done:
        pop  si
        pop  ax
        ret
VID_PUTS ENDP

; Fill row DH with char AL and color AH
VID_FILL_ROW PROC
        push dx
        mov  dl, 0
mn_vf_loop:
        call VID_PUTC
        inc  dl
        cmp  dl, 80
        jb   mn_vf_loop
        pop  dx
        ret
VID_FILL_ROW ENDP

; Write unsigned 16-bit AX as decimal with color BL at DH, DL (returns DL after digits)
VID_PRINT_NUM PROC
        push ax
        push bx
        push cx
        push si
        push di

        mov  si, bx                 ; save color attribute in SI low byte
        mov  di, dx                 ; save (DH=row, DL=col)
        mov  bx, 10
        xor  cx, cx
mn_vpn_div:
        xor  dx, dx
        div  bx
        push dx                     ; digits pushed in reverse order
        inc  cx
        test ax, ax
        jnz  mn_vpn_div

        mov  dx, di                 ; restore (DH=row, DL=col)
        mov  ax, si
        mov  ah, al                 ; AH = color attribute
mn_vpn_out:
        pop  bx
        mov  al, bl
        add  al, '0'
        call VID_PUTC
        inc  dl
        loop mn_vpn_out

        pop  di
        pop  si
        pop  cx
        pop  bx
        pop  ax
        ret
VID_PRINT_NUM ENDP

INCLUDE hangman.inc
INCLUDE typing.inc
INCLUDE rps.inc

END MAIN
