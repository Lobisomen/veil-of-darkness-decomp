; The timer that plays the music, and the waiting times of the AdLib card.
dgroup  group _DATA
_DATA   segment word public 'DATA'
        extrn _adlib_on:byte
        extrn _adlib_address_port:byte
; The timer has a stack of its own.
        db      200h dup ('S')
        public _timer_stack_end
_timer_stack_end label byte
        dw      0
        public _timer_now
_timer_now label byte
        dw      0
        public _adlib_delay_short
_adlib_delay_short label byte
        dw      0
        public _adlib_delay_long
_adlib_delay_long label byte
        dw      0
        public _timer_old_offset
_timer_old_offset label byte
        dw      0
        public _timer_old_segment
_timer_old_segment label byte
        dw      0
_DATA   ends
        extrn _music_step:far
TIMER_TEXT segment word public 'CODE'
        assume cs:TIMER_TEXT, ds:dgroup
timer_high           dw 0
timer_low            dw 0
timer_sum            dw 0
timer_old_offset     dw 0
timer_old_segment    dw 0
timer_data           dw 0
timer_stack_segment  dw 0
timer_stack_offset   dw 0
timer_count          dw 0
timer_busy           db 0

; AX = pause between two ticks, for the timer chip.
; CODE.2 192f:001d timer_send
        public _timer_send
_timer_send proc far
        push    ax
        mov     al, 36h
        out     43h, al
        pop     ax
        out     40h, al
        xchg    ah, al
        out     40h, al
        xchg    ah, al
        ret
_timer_send endp

; (rate)
; CODE.2 192f:002c timer_rate_set
        public _timer_rate_set
_timer_rate_set proc far
        push    bp
        mov     bp, sp
        mov     ax, word ptr [bp + 6]
        pushf
        cli
        mov     word ptr cs:timer_low, ax
        cmp     ax, 1
        mov     word ptr cs:timer_high, 0
        adc     word ptr cs:timer_high, 0
        call    far ptr _timer_send
        popf
        sti
        pop     bp
        ret
_timer_rate_set endp

;
; CODE.2 192f:0051 timer_start
        public _timer_start
_timer_start proc far
        push    ax
        push    dx
        xor     ax, ax
        call    far ptr _timer_send
        mov     word ptr cs:timer_high, 1
        mov     word ptr cs:timer_low, ax
        mov     word ptr cs:timer_sum, ax
        mov     byte ptr cs:timer_busy, 0
        mov     ax, ds
        mov     word ptr cs:timer_data, ax
        push    es
        mov     ah, 35h
        mov     al, 8
        int     21h
        mov     word ptr cs:timer_old_offset, bx
        mov     word ptr cs:timer_old_segment, es
        pop     es
        push    ds
        mov     ah, 25h
        mov     al, 8
        mov     dx, offset _timer_interrupt
        mov     bx, cs
        mov     ds, bx
        int     21h
        pop     ds
        pop     dx
        pop     ax
        ret
_timer_start endp

;
; CODE.2 192f:0099 timer_stop
        public _timer_stop
_timer_stop proc far
        xor     ax, ax
        call    far ptr _timer_send
        push    ds
        mov     ah, 25h
        mov     al, 8
        lds     dx, dword ptr cs:timer_old_offset
        int     21h
        pop     ds
        ret
_timer_stop endp

; In how many ticks the music goes on. (count)
; CODE.2 192f:00ae timer_count_set
        public _timer_count_set
_timer_count_set proc far
        push    bp
        mov     bp, sp
        pushf
        cli
        mov     ax, word ptr [bp + 6]
        mov     word ptr cs:timer_count, ax
        popf
        sti
        pop     bp
        ret
_timer_count_set endp

; Calls the old handler at its own speed, and music_step on a stack of its own.
; CODE.2 192f:00be timer_interrupt
        public _timer_interrupt
_timer_interrupt proc far
        push    ax
        mov     ax, word ptr cs:timer_low
        add     word ptr cs:timer_sum, ax
        mov     ax, word ptr cs:timer_high
        adc     ax, 0
        jne     timer_old_call
        mov     al, 20h
        out     20h, al
        jmp     timer_music_check
timer_old_call:
        pushf
        call    dword ptr cs:timer_old_offset
timer_music_check:
        dec     word ptr cs:timer_count
        jne     timer_end
        cmp     byte ptr cs:timer_busy, 0
        jne     timer_end
        push    bx
        push    cx
        push    dx
        push    ds
        push    es
        push    si
        push    di
        push    bp
        mov     word ptr cs:timer_stack_segment, ss
        mov     word ptr cs:timer_stack_offset, sp
        mov     ax, word ptr cs:timer_data
        mov     es, ax
        mov     ds, ax
        mov     ss, ax
        mov     sp, offset dgroup:_timer_stack_end
timer_music_next:
        inc     byte ptr cs:timer_busy
        sti
        call    far ptr _music_step
        cli
        dec     byte ptr cs:timer_busy
        mov     bx, word ptr cs:timer_count
        neg     bx
        cmp     bx, ax
        jb      timer_music_done
        mov     word ptr cs:timer_count, 0
        jmp     short timer_music_next
timer_music_done:
        add     word ptr cs:timer_count, ax
        mov     bx, word ptr cs:timer_stack_segment
        mov     ss, bx
        mov     sp, word ptr cs:timer_stack_offset
        sti
        pop     bp
        pop     di
        pop     si
        pop     es
        pop     ds
        pop     dx
        pop     cx
        pop     bx
timer_end:
        pop     ax
        iret
_timer_interrupt endp
        db      0

; Turns AX around, which ends the waiting in adlib_delay_find.
; CODE.2 192f:014e delay_interrupt
        public _delay_interrupt
_delay_interrupt proc far
        not     ax
        push    ax
        mov     al, 20h
        out     20h, al
        pop     ax
        iret
_delay_interrupt endp

;
; CODE.2 192f:0157 delay_timer_send
        public _delay_timer_send
_delay_timer_send proc far
        pushf
        cli
        mov     word ptr _timer_now, ax
        mov     al, 36h
        out     43h, al
        mov     ax, word ptr _timer_now
        out     40h, al
        xchg    al, ah
        out     40h, al
        popf
        ret
_delay_timer_send endp

; Measures how fast the computer counts.
; CODE.2 192f:016b adlib_delay_find
        public _adlib_delay_find
_adlib_delay_find proc far
        mov     ax, 3508h
        int     21h
        mov     ax, es
        mov     word ptr _timer_old_segment, ax
        mov     word ptr _timer_old_offset, bx
        cli
        in      al, 21h
        mov     word ptr _adlib_delay_short, ax
        mov     al, 0feh
        out     21h, al
        mov     ax, 1b58h
        call    far ptr _delay_timer_send
        push    ds
        mov     ax, cs
        mov     ds, ax
        mov     dx, offset _delay_interrupt
        mov     ax, 2508h
        int     21h
        pop     ds
        sub     ax, ax
        sub     cx, cx
        sti
delay_wait_first:
        or      ax, ax
        je      delay_wait_first
delay_wait_second:
        or      ax, ax
        jne     delay_wait_second
delay_count:
        nop
        inc     cx
        or      ax, ax
        je      delay_count
        cli
        mov     ax, word ptr _adlib_delay_short
        out     21h, al
        mov     ax, 0ffffh
        call    far ptr _delay_timer_send
        push    ds
        mov     ax, word ptr _timer_old_segment
        mov     dx, word ptr _timer_old_offset
        mov     ds, ax
        mov     ax, 2508h
        int     21h
        pop     ds
        sti
        mov     ax, cx
        shr     cx, 1
        add     ax, cx
        mov     cl, 0ah
        shr     ax, cl
        mov     word ptr _adlib_delay_short, ax
        mov     cx, ax
        shl     cx, 1
        add     ax, cx
        shl     cx, 1
        add     ax, cx
        mov     word ptr _adlib_delay_long, ax
        ret
_adlib_delay_find endp

; (register, value)
; CODE.2 192f:01e6 adlib_send
        public _adlib_send
_adlib_send proc far
        cmp     byte ptr _adlib_on, 1
        jne     adlib_send_end
        push    bp
        mov     bp, sp
        mov     dx, word ptr _adlib_address_port
        mov     ax, word ptr [bp + 6]
        out     dx, al
        mov     cx, word ptr _adlib_delay_short
adlib_pause_short:
        nop
        nop
        nop
        dec     cx
        or      cx, cx
        jne     adlib_pause_short
        inc     dx
        mov     ax, word ptr [bp + 8]
        out     dx, al
        dec     dx
        mov     cx, word ptr _adlib_delay_long
adlib_pause_long:
        nop
        nop
        nop
        dec     cx
        or      cx, cx
        jne     adlib_pause_long
        pop     bp
adlib_send_end:
        ret
_adlib_send endp

; AH = register, AL = value.
; CODE.2 192f:0218 adlib_send_ax
        public _adlib_send_ax
_adlib_send_ax proc far
        push    ax
        push    bx
        push    cx
        push    dx
        xor     bh, bh
        mov     bl, al
        push    bx
        mov     bl, ah
        push    bx
        call    far ptr _adlib_send
        pop     ax
        pop     ax
        pop     dx
        pop     cx
        pop     bx
        pop     ax
        ret
_adlib_send_ax endp

; Waits until the card answers AL. Carry: it did not.
; CODE.2 192f:0230 adlib_status_wait
        public _adlib_status_wait
_adlib_status_wait proc far
        push    cx
        push    dx
        mov     cx, 40h
        mov     ah, al
        and     ah, 0e0h
        mov     dx, word ptr _adlib_address_port
adlib_status_read:
        in      al, dx
        and     al, 0e0h
        cmp     ah, al
        je      adlib_status_good
        loop    adlib_status_read
        stc
        jmp     short adlib_status_end
adlib_status_good:
        clc
adlib_status_end:
        pop     dx
        pop     cx
        ret
_adlib_status_wait endp

; Returns 1 if there is an AdLib card.
; CODE.2 192f:024e adlib_find
        public _adlib_find
_adlib_find proc far
        mov     ax, 100h
        call    far ptr _adlib_send_ax
        mov     ax, 460h
        call    far ptr _adlib_send_ax
        mov     ax, 480h
        call    far ptr _adlib_send_ax
        mov     al, 0
        call    far ptr _adlib_status_wait
        jb      adlib_missing
        mov     ax, 2ffh
        call    far ptr _adlib_send_ax
        mov     ax, 421h
        call    far ptr _adlib_send_ax
        mov     al, 0c0h
        call    far ptr _adlib_status_wait
        jb      adlib_missing
        mov     ax, 460h
        call    far ptr _adlib_send_ax
        mov     ax, 480h
        call    far ptr _adlib_send_ax
        mov     ax, 1
        ret
adlib_missing:
        mov     ax, 0
        ret
_adlib_find endp
TIMER_TEXT ends
        end
