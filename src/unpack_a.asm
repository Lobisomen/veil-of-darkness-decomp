; Assembly helpers of the engine: end of a sound, processor, LZSS, splitting of sprites.
dgroup  group _DATA
_DATA   segment word public 'DATA'
        extrn _unpack_ready:byte
_DATA   ends
        extrn _sample_unlock:far
ENGINE_TEXT segment byte public 'CODE'
        assume cs:ENGINE_TEXT, ds:dgroup
        extrn _unpack_byte:near
        extrn _unpack_lzss_put:near

; The sound driver calls this when a sound has ended.
; CODE.2 122e:3a0a sample_ended
        public _sample_ended
_sample_ended proc far
        pushf
        push    es
        push    ds
        push    dx
        push    cx
        push    bx
        push    ax
        push    si
        push    di
        and     byte ptr es:[bx], 0ffh
        jne     sample_ended_end
        mov     ax, dgroup
        mov     ds, ax
        call    far ptr _sample_unlock
sample_ended_end:
        pop     di
        pop     si
        pop     ax
        pop     bx
        pop     cx
        pop     dx
        pop     ds
        pop     es
        popf
        clc
        ret
_sample_ended endp

; Which processor: 86, 186, 286 or 386. The numbers are in hex, except 86.
; CODE.2 122e:3a2e cpu_find
        public _cpu_find
_cpu_find proc far
        pushf
        xor     ax, ax
        push    ax
        popf
        pushf
        pop     ax
        and     ax, 8000h
        cmp     ax, 8000h
        je      cpu_is_older
        mov     ax, 7000h
        push    ax
        popf
        pushf
        pop     ax
        and     ax, 7000h
        je      cpu_is_286
        mov     ax, 182h
        jmp     short cpu_known
cpu_is_286:
        mov     ax, 11eh
        jmp     short cpu_known
cpu_is_older:
        mov     ax, 0ffffh
        mov     cl, 21h
        shl     ax, cl
        jne     cpu_is_186
        mov     ax, 56h
        jmp     short cpu_known
cpu_is_186:
        mov     ax, 0bah
cpu_known:
        popf
        ret
_cpu_find endp

; LZSS with a window of 4096 bytes. unpack_byte reads, unpack_lzss_put writes.
; CODE.2 122e:3a66 unpack_lzss_run
        public _unpack_lzss_run
_unpack_lzss_run proc far
        push    bp
        mov     bp, sp
        sub     sp, 16h
        cld
        push    si
        push    di
        push    es
        lea     di, [lzss_window]
        mov     ax, cs
        mov     es, ax
        mov     al, 0feh
        mov     cx, 0feeh
        rep stosb
        mov     ax, 0feeh
        mov     word ptr [bp - 8], ax
        xor     si, si
lzss_next:
        shr     si, 1
        test    si, 100h
        jne     lzss_flag_test
        cmp     byte ptr _unpack_ready, 1
        jne     lzss_flags_read
        jmp     near ptr lzss_end
lzss_flags_read:
        call    _unpack_byte
        mov     ah, 0ffh
        mov     si, ax
lzss_flag_test:
        test    si, 1
        je      lzss_piece
        cmp     byte ptr _unpack_ready, 1
        jne     lzss_byte
        jmp     near ptr lzss_end
lzss_byte:
        call    _unpack_byte
        xor     ah, ah
        push    ax
        call    _unpack_lzss_put
        pop     ax
        mov     bx, word ptr [bp - 8]
        mov     byte ptr cs:[bx + lzss_window], al
        inc     bx
        and     bx, 0fffh
        mov     word ptr [bp - 8], bx
        jmp     lzss_again
lzss_piece:
        cmp     byte ptr _unpack_ready, 1
        je      lzss_end
        call    _unpack_byte
        mov     word ptr [bp - 2], ax
        cmp     byte ptr _unpack_ready, 1
        je      lzss_end
        call    _unpack_byte
        mov     di, ax
        and     ax, 0f0h
        shl     ax, 1
        shl     ax, 1
        shl     ax, 1
        shl     ax, 1
        or      ax, word ptr [bp - 2]
        mov     word ptr [bp - 2], ax
        and     di, 0fh
        add     di, 2
        xor     cx, cx
        mov     word ptr [bp - 6], cx
lzss_piece_byte:
        mov     bx, word ptr [bp - 2]
        add     bx, word ptr [bp - 6]
        and     bx, 0fffh
        xor     ax, ax
        mov     al, byte ptr cs:[bx + lzss_window]
        push    ax
        call    _unpack_lzss_put
        pop     ax
        mov     bx, word ptr [bp - 8]
        mov     byte ptr cs:[bx + lzss_window], al
        inc     bx
        and     bx, 0fffh
        mov     word ptr [bp - 8], bx
        inc     word ptr [bp - 6]
        cmp     word ptr [bp - 6], di
        jle     lzss_piece_byte
lzss_again:
        jmp     near ptr lzss_next
lzss_end:
        pop     es
        pop     di
        pop     si
        mov     sp, bp
        pop     bp
        ret
_unpack_lzss_run endp
lzss_window db 4113 dup (0)

; Changes the order of the parts of sprites that are one line high, from planes to rows. (sprites)
; CODE.2 122e:4b4b sprites_split
        public _sprites_split
_sprites_split proc far
        push    bp
        mov     bp, sp
        sub     sp, 1eh
        push    es
        push    ds
        push    si
        push    di
        push    cx
        push    dx
        push    bx
        push    ax
        les     di, dword ptr [bp + 6]
        cmp     byte ptr es:[di + 4], 1
        je      split_start
        jmp     near ptr split_end
split_start:
        push    cs
        pop     ds
        mov     word ptr [bp - 1ch], ds
        mov     word ptr [bp - 1eh], offset lzss_window
        mov     word ptr [bp - 0ah], di
        mov     word ptr [bp - 10h], di
        mov     word ptr [bp - 8], es
        mov     word ptr [bp - 0eh], es
        add     word ptr [bp - 0ah], 7
        add     word ptr [bp - 10h], 7
        test    byte ptr es:[di + 6], 80h
        je      split_sizes
        inc     word ptr [bp - 0ah]
        inc     word ptr [bp - 10h]
split_sizes:
        mov     ax, word ptr es:[di]
        mov     word ptr [bp - 4], ax
        mov     al, byte ptr es:[di + 5]
        xor     ah, ah
        shl     ax, 1
        mov     word ptr [bp - 2], ax
        mov     ax, 4
        mov     bx, word ptr es:[di + 2]
        mul     bx
        mov     word ptr [bp - 6], ax
        mov     cx, ax
        shl     ax, 1
        mov     dx, ax
        xor     bx, bx
        xor     ax, ax
split_order:
        mov     word ptr cs:[bx + lzss_window], ax
        add     bx, 8
        inc     ax
        cmp     bx, dx
        jb      split_order_next
        sub     bx, dx
        add     bx, 2
split_order_next:
        loop    split_order
        dec     word ptr [bp - 6]
        mov     ax, word ptr [bp - 2]
        add     word ptr [bp - 0ah], ax
        mov     word ptr [bp - 14h], 1
split_row:
        les     di, dword ptr [bp - 1eh]
        mov     ax, word ptr [bp - 14h]
        shl     ax, 1
        add     di, ax
        shr     ax, 1
        mov     bx, word ptr es:[di]
        mov     cx, word ptr [bp - 6]
        push    di
        repne scasw
        sub     di, 2
        mov     ax, word ptr es:[di]
        mov     word ptr es:[di], bx
        sub     di, offset lzss_window
        shr     di, 1
        mov     word ptr [bp - 16h], di
        pop     di
        mov     word ptr es:[di], ax
        mov     cx, word ptr [bp - 2]
        les     di, dword ptr [bp - 10h]
        mov     ax, word ptr [bp - 14h]
        shr     ax, 1
        shr     ax, 1
        mov     bx, word ptr [bp - 4]
        mul     bx
        add     di, ax
        mov     ax, word ptr [bp - 14h]
        and     ax, 3
        mov     bx, word ptr [bp - 2]
        mul     bx
        add     di, ax
        push    es
        push    di
        lds     si, dword ptr [bp - 10h]
        mov     ax, word ptr [bp - 16h]
        shr     ax, 1
        shr     ax, 1
        mov     bx, word ptr [bp - 4]
        mul     bx
        add     si, ax
        mov     ax, word ptr [bp - 16h]
        and     ax, 3
        mov     bx, word ptr [bp - 2]
        mul     bx
        add     si, ax
split_swap:
        mov     al, byte ptr es:[di]
        mov     ah, byte ptr [si]
        mov     byte ptr es:[di], ah
        mov     byte ptr [si], al
        inc     di
        inc     si
        loop    split_swap
        pop     si
        pop     ds
        les     di, dword ptr [bp - 0ah]
        mov     cx, word ptr [bp - 2]
        rep movsb
        inc     word ptr [bp - 14h]
        mov     ax, word ptr [bp - 2]
        add     word ptr [bp - 0ah], ax
        dec     word ptr [bp - 6]
        je      split_head
        jmp     near ptr split_row
split_head:
        les     di, dword ptr [bp + 6]
        mov     ax, word ptr es:[di + 2]
        mov     byte ptr es:[di + 4], al
        mov     word ptr es:[di + 2], 1
        xor     ax, ax
        xor     bx, bx
        mov     al, byte ptr es:[di + 4]
        mov     bl, byte ptr es:[di + 5]
        shl     bx, 1
        shl     bx, 1
        shl     bx, 1
        mul     bx
        test    byte ptr es:[di + 6], 80h
        je      split_head_size
        inc     ax
split_head_size:
        mov     word ptr es:[di], ax
split_end:
        pop     ax
        pop     bx
        pop     dx
        pop     cx
        pop     di
        pop     si
        pop     ds
        pop     es
        mov     sp, bp
        pop     bp
        ret
_sprites_split endp
ENGINE_TEXT ends
        end
