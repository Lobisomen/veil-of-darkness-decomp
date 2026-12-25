; VEIL.COM, the launcher. It finds the screen, loads the drivers and runs CODE.1 and CODE.2.
CODE    segment para public 'CODE'
        assume cs:CODE, ds:CODE, es:CODE, ss:CODE
        org     100h

; Gives back the memory above the program.
start:
        mov     sp, offset program_end - 2
        mov     bx, (offset program_end - start + 100h + 15) / 10h
        mov     ah, 4ah
        int     21h
        jae     options_read
        mov     dx, offset error_shrink
        mov     ah, 9
        int     21h
        jmp     stop

; Reads the command line, letter by letter: r s i m = a digit that is passed on, c e v x t = screen (with a 1 after it: the next letter of the
; alphabet), ? = help, * = memory.
options_read:
        mov     bx, 80h
        mov     cl, byte ptr [bx]
        cmp     cl, 0
        jne     options_start
options_end:
        jmp     drivers_load
options_start:
        inc     bx
option_next:
        cmp     cl, 0
        je      options_end
        cmp     byte ptr [bx], 20h
        jne     option_read
        inc     bx
        dec     cl
        jne     option_next
        jmp     drivers_load
argument_4:
        mov     argument, 34h
        jmp     option_next
argument_3:
        mov     argument, 33h
        jmp     option_next
argument_2:
        mov     argument, 32h
        jmp     option_next
argument_1:
        mov     argument, 31h
        jmp     option_next
card_set:
        mov     byte ptr graphics_name, al
        cmp     cl, 0
        je      drivers_load
        cmp     byte ptr [bx], 31h
        jne     option_next
        inc     byte ptr graphics_name
        inc     bx
        dec     cl
        jmp     option_next
option_read:
        mov     al, byte ptr [bx]
        inc     bx
        dec     cl
        cmp     al, 'r'
        je      argument_4
        cmp     al, 'R'
        je      argument_4
        cmp     al, 's'
        je      argument_2
        cmp     al, 'S'
        je      argument_2
        cmp     al, 'i'
        je      argument_1
        cmp     al, 'I'
        je      argument_1
        cmp     al, 'M'
        je      argument_3
        cmp     al, 'm'
        je      argument_3
        cmp     al, 'c'
        je      card_set
        cmp     al, 'C'
        je      card_set
        cmp     al, 'e'
        je      card_set
        cmp     al, 'E'
        je      card_set
        cmp     al, 'v'
        je      card_set
        cmp     al, 'V'
        je      card_set
        cmp     al, 'x'
        je      card_set
        cmp     al, 'X'
        je      card_set
        cmp     al, 't'
        je      card_set
        cmp     al, 'T'
        je      card_set
        cmp     al, '?'
        je      option_help
        cmp     al, '*'
        je      option_memory
        jmp     option_next
option_memory:
        call    memory_show
        jmp     quit
option_help:
        call    help_show
        jmp     quit

; Loads the drivers and runs the two programs in turn, as long as CODE.2 ends with 10.
drivers_load:
        mov     al, byte ptr graphics_name
        cmp     al, 'Z'
        jne     drivers_start
        call    card_find
drivers_start:
        mov     al, 60h
        call    vectors_keep
        mov     dx, offset graphics_name
        mov     al, 60h
        call    driver_start
        mov     dx, offset sound_name
        mov     al, 61h
        mov     cx, 0
        call    driver_load
game_run:
        mov     dx, offset code_1
        call    program_run
        cmp     al, 0
        jne     game_end
        mov     dx, offset code_2
        call    program_run
        cmp     al, 0ah
        je      game_run
game_end:
        mov     bx, 4
        mov     al, 0
        int     61h
        pop     ax
        mov     bx, 9
        int     61h
        pop     ax
        mov     al, 60h
        call    vectors_restore
        mov     ax, 4c00h
        int     21h

; Finds out which screen the computer has: v = VGA, e = EGA, t = Tandy, c = CGA.
card_find:
        mov     graphics_name, 76h
        mov     ax, 1a00h
        int     10h
        cmp     al, 1ah
        je      card_found
        mov     bl, 10h
        mov     ah, 12h
        int     10h
        cmp     bl, 10h
        jne     card_is_ega
        mov     ax, offset tandy_text
        mov     bx, 0f000h
        mov     es, bx
        xor     bx, bx
        cld
        mov     dx, 0ffffh
tandy_search:
        mov     si, ax
        mov     di, bx
        mov     cx, 5
        repe cmpsb
        je      card_is_tandy
        inc     bx
        dec     dx
        jne     tandy_search
        mov     graphics_name, 63h
        jmp     short card_found
card_is_tandy:
        mov     graphics_name, 74h
        mov     argument, 33h
        jmp     short card_found
card_is_ega:
        mov     graphics_name, 65h
card_found:
        ret

; Puts "More" in the top right corner.
more_put:
        push    si
        push    di
        mov     di, 0b800h
        mov     es, di
        mov     di, 98h
        mov     si, offset more_text
        mov     cx, 8
        rep movsb
        pop     di
        pop     si
        ret

; Shows the file HELP., 25 lines at a time.
help_show:
        mov     dx, offset help_name
        mov     ax, 3d00h
        int     21h
        jb      help_missing
        mov     bx, ax
        mov     si, offset letter
        xor     di, di
help_letter:
        mov     dx, offset letter
        mov     cx, 1
        mov     ah, 3fh
        int     21h
        cmp     ax, 0
        je      help_close
        mov     dl, byte ptr [si]
        cmp     dl, 0dh
        jne     help_put
        inc     di
        cmp     di, 19h
        jl      help_put
        call    more_put
        push    dx
        mov     ah, 2
        mov     dx, 4ch
        mov     bh, 0
        int     10h
        xor     di, di
        mov     ax, 0c08h
        int     21h
        push    ax
        mov     ah, 2
        mov     dx, 184fh
        mov     bh, 0
        int     10h
        pop     ax
        pop     dx
        cmp     al, 1bh
        jne     help_put
        mov     ah, 2
        mov     dx, 1800h
        mov     bh, 0
        int     10h
        mov     ah, 2
        mov     dl, 0ah
        int     21h
        je      help_close
help_put:
        mov     ah, 2
        int     21h
        jmp     help_letter
help_close:
        mov     ah, 3eh
        int     21h
        ret
help_missing:
        mov     dx, offset letter
        mov     ah, 9
        int     21h
        ret

; Shows how much memory there is.
memory_show:
        int     12h
        mov     si, ax
        mov     bx, offset total_text
        call    number_put
        mov     bx, 0ffffh
        mov     ah, 48h
        int     21h
        add     bx, 91h
        mov     cl, 6
        shr     bx, cl
        mov     di, bx
        mov     ax, bx
        mov     bx, offset free_text
        call    number_put
        mov     ax, si
        sub     ax, di
        mov     bx, offset used_text
        call    number_put
        mov     dx, offset total_text
        mov     ah, 9
        int     21h
        ret

; Writes the number AX with three digits to BX.
number_put:
        mov     dl, 0ah
        add     bx, 2
        mov     cx, 3
number_digit:
        div     dl
        add     ah, 30h
        mov     byte ptr [bx], ah
        dec     bx
        xor     ah, ah
        cmp     al, 0
        loopne  number_digit
        ret

; Keeps the addresses of the interrupts AL and AL + 1.
vectors_keep:
        mov     cs:vectors_kept, 1
        mov     ah, 35h
        push    ax
        int     21h
        mov     ax, es
        mov     word ptr cs:vector_1, ax
        mov     word ptr cs:vector_1+2, bx
        pop     ax
        inc     al
        int     21h
        mov     ax, es
        mov     word ptr cs:vector_2, ax
        mov     word ptr cs:vector_2+2, bx
        ret

; Puts them back.
vectors_restore:
        cmp     byte ptr cs:vectors_kept, 1
        jne     vectors_done
        push    ds
        mov     cs:vectors_kept, 0
        mov     ah, 25h
        push    ax
        mov     dx, word ptr cs:vector_1
        mov     ds, dx
        mov     dx, word ptr cs:vector_1+2
        int     21h
        pop     ax
        inc     al
        mov     dx, word ptr cs:vector_2
        mov     ds, dx
        mov     dx, word ptr cs:vector_2+2
        int     21h
        pop     ds
vectors_done:
        ret

; Loads the graphics driver DX for interrupt AL and starts it. Its first instruction is the start, the address 3 is for the calls.
driver_start:
        mov     cx, 3
        call    driver_load
        sub     dx, 3
        mov     word ptr cs:driver, dx
        mov     dx, es
        mov     word ptr cs:driver+2, dx
        call    dword ptr cs:driver
        cmp     ax, 0
        jne     driver_failed
        ret
driver_failed:
        mov     dx, offset error_driver
        mov     ah, 9
        int     21h
        jmp     stop

; Loads the file DX into memory of its own and lets the interrupt AL point to it, CX bytes after its start. Returns ES = its segment.
; Note: a jump to read_failed after the memory was taken leaves DS wrong, so the message would not be the right one.
driver_load:
        push    ds
        push    cx
        push    ax
        mov     ax, 3d00h
        int     21h
        jb      read_failed
        mov     bx, ax
        mov     ax, 4202h
        xor     cx, cx
        xor     dx, dx
        int     21h
        jb      read_failed
        mov     si, ax
        xchg    ax, bx
        add     bx, 10h
        shr     bx, 1
        shr     bx, 1
        shr     bx, 1
        shr     bx, 1
        mov     dx, ax
        mov     ah, 48h
        int     21h
        jae     driver_read
        mov     dx, offset error_memory
        mov     ah, 9
        int     21h
        jmp     stop
driver_read:
        mov     ds, ax
        mov     ax, 4200h
        mov     bx, dx
        xor     cx, cx
        xor     dx, dx
        int     21h
        jb      read_failed
        mov     ah, 3fh
        mov     cx, si
        xor     dx, dx
        int     21h
        jae     read_done
read_failed:
        mov     dx, offset error_read
        mov     ah, 9
        int     21h
        jmp     stop
read_done:
        mov     ah, 3eh
        int     21h
        jb      read_failed
        pop     ax
        pop     cx
        add     dx, cx
        mov     ah, 25h
        int     21h
        push    ds
        pop     es
        pop     ds
        ret

; Runs the program DX. Returns AL = the number it ended with.
program_run:
        mov     ax, cs
        mov     word ptr tail_segment, ax
        mov     word ptr fcb_1_segment, ax
        mov     word ptr fcb_2_segment, ax
        mov     bx, offset parameters
        mov     word ptr stack_kept, sp
        mov     es, ax
        mov     ax, 4b00h
        int     21h
        mov     cx, cs
        mov     ss, cx
        mov     sp, word ptr cs:stack_kept
        mov     ds, cx
        mov     es, cx
        jb      program_failed
        mov     ah, 4dh
        int     21h
        ret

; All errors end here.
program_failed:
        mov     dx, offset error_program
        mov     ah, 9
        int     21h
stop:
        mov     al, 60h
        call    vectors_restore
quit:
        mov     ax, 4c0ah
        int     21h

error_program db 'ERROR: Unable to run subprogram.', 0ah, 0dh, '$'
error_shrink db 'ERROR: Unable to DOS free memory.', 0ah, 0dh, '$'
error_memory db 'ERROR: Unable to allocate memory for driver.', 0ah, 0dh, '$'
error_driver db 'ERROR: Graphic driver initialization error.', 0ah, 0dh, '$'
error_read   db 'ERROR: Read error.', 0ah, 0dh, '$'
letter       db 'Sorry, no help available.', 0ah, 0dh, '$'   ; its first byte also holds the letter read from HELP.
total_text   db '   K Total Memory  '
free_text    db '   K Free  '
used_text    db '   K Used', 0ah, 0dh, '$'
tandy_text   db 'Tandy'
code_1       db 'CODE.1', 0
code_2       db 'CODE.2', 0
graphics_name db 'Z.', 0         ; Z = not chosen
sound_name   db 'S.', 0
help_name    db 'HELP.', 0
more_text    db 'M', 1fh, 'o', 1fh, 'r', 1fh, 'e', 1fh  ; letters with their colors
vectors_kept db 0
vector_1     dw 0, 0             ; segment, then offset
vector_2     dw 0, 0
driver       dw 0, 0
stack_kept   dw 0
parameters   dw 0                ; for DOS: environment, command line, two file blocks
             dw offset command_tail
tail_segment dw 0
             dw 5ch
fcb_1_segment dw 0
             dw 6ch
fcb_2_segment dw 0
command_tail db 2, ' '
; CODE.1 and CODE.2 only look whether there is a word at all. The digit is not read.
argument        db '0', 0dh, 4fh dup (0)
             db 20h dup ('stack   ')
program_end  label byte
CODE    ends
        end     start
