; Drawing of sprites in assembly. The routines write numbers into their own code while they run.
; Such a number (3cdfh or 0dfh before the first run) is part of the instruction at a label: label + 1 or label + 2.
dgroup  group _DATA
_DATA   segment word public 'DATA'
_DATA   ends
ENGINE_TEXT segment byte public 'CODE'
        assume cs:ENGINE_TEXT, ds:dgroup

; Draws a sprite in another size on the screen, with its colors changed by sprite_colors.
; (size, whole, sprite, screen, plane)
; CODE.2 122e:03d2 sprites_draw_stencil
        public _sprites_draw_stencil
_sprites_draw_stencil proc far
        push    bp
        mov     bp, sp
        push    bp
        push    ds
        push    si
        push    es
        push    di
        mov     al, 1
        mov     byte ptr cs:stencil_from_plane+1, al
        mov     ax, word ptr [bp + 12h]
        mov     ah, 2
        xchg    ah, al
        mov     word ptr cs:stencil_to_plane+1, ax
        les     di, dword ptr [bp + 0eh]
        lds     si, dword ptr [bp + 0ah]
        mov     ax, word ptr [bp + 6]
        mov     word ptr cs:stencil_column_size+2, ax
        mov     word ptr cs:stencil_row+2, ax
        mov     bx, word ptr [bp + 8]
        xchg    bp, bx
        mov     bx, offset sprite_colors
        xchg    bp, bx
        xor     ah, ah
        mov     al, byte ptr [si + 5]
        shl     ax, 1
        mov     word ptr cs:stencil_plane_step+2, ax
        shl     ax, 1
        shl     ax, 1
        mov     cx, ax
        inc     ax
        mov     word ptr cs:stencil_row_step+2, ax
        dec     ax
        dec     ax
        mov     word ptr cs:stencil_plane_back+2, ax
        mov     ax, word ptr [si + 2]
        mov     word ptr cs:stencil_rows+1, ax
        mov     al, byte ptr [si + 7]
        mov     byte ptr cs:stencil_see_through+1, al
        jmp     short stencil_start
stencil_start:
        mov     dx, bx
        shr     dx, 1
        add     si, 7
        inc     si
stencil_column:
        push    si
stencil_column_size:
        add     dx, 3cdfh
stencil_column_again:
        cmp     dx, bx
        jb      stencil_column_end
        sub     dx, bx
        push    dx
        push    si
        push    di
        mov     dx, bx
        shr     dx, 1
        push    cx
        push    dx
        mov     dx, 3c4h
stencil_to_plane:
        mov     ax, 3cdfh
        out     dx, ax
        pop     dx
stencil_rows:
        mov     cx, 3cdfh
stencil_row:
        add     dx, 3cdfh
        cmp     dx, bx
        jb      stencil_row_step
stencil_see_through:
        mov     ah, 0dfh
        mov     al, byte ptr [si]
        push    ds
        push    cs
        pop     ds
        xchg    bp, bx
        xlatb
        xchg    bp, bx
        pop     ds
stencil_point:
        cmp     al, ah
        je      stencil_point_skip
        mov     byte ptr es:[di], al
stencil_point_skip:
        add     di, 50h
        sub     dx, bx
        cmp     dx, bx
        jae     stencil_point
stencil_row_step:
        add     si, 3cdfh
        loop    stencil_row
        pop     cx
        pop     di
        pop     si
        pop     dx
        mov     al, byte ptr cs:stencil_to_plane+2
        shl     al, 1
        and     al, 0fh
        jne     stencil_to_plane_keep
        mov     al, 1
        inc     di
stencil_to_plane_keep:
        mov     byte ptr cs:stencil_to_plane+2, al
        jmp     short stencil_column_again
stencil_column_end:
        pop     si
stencil_plane_step:
        add     si, 3cdfh
stencil_from_plane:
        mov     al, 0dfh
        shl     al, 1
        and     al, 0fh
        jne     stencil_from_plane_keep
        mov     al, 1
stencil_plane_back:
        sub     si, 3cdfh
stencil_from_plane_keep:
        mov     byte ptr cs:stencil_from_plane+1, al
        jmp     short stencil_column_next
stencil_column_next:
        loop    stencil_column
        mov     ax, 0ff02h
        mov     dx, 3c4h
        out     dx, ax
        pop     di
        pop     es
        pop     si
        pop     ds
        pop     bp
        mov     sp, bp
        pop     bp
        ret
_sprites_draw_stencil endp

; The same with the colors as they are.
; CODE.2 122e:04c6 sprites_draw_solid
        public _sprites_draw_solid
_sprites_draw_solid proc far
        push    bp
        mov     bp, sp
        push    ds
        push    si
        push    es
        push    di
        mov     al, 1
        mov     byte ptr cs:solid_from_plane+1, al
        mov     ax, word ptr [bp + 12h]
        mov     ah, 2
        xchg    ah, al
        mov     word ptr cs:solid_to_plane+1, ax
        les     di, dword ptr [bp + 0eh]
        lds     si, dword ptr [bp + 0ah]
        mov     bx, word ptr [bp + 8]
        mov     ax, word ptr [bp + 6]
        mov     word ptr cs:solid_column_size+2, ax
        mov     word ptr cs:solid_row+2, ax
        xor     ah, ah
        mov     al, byte ptr [si + 5]
        shl     ax, 1
        mov     word ptr cs:solid_plane_step+2, ax
        shl     ax, 1
        shl     ax, 1
        mov     cx, ax
        inc     ax
        mov     word ptr cs:solid_row_step+2, ax
        dec     ax
        dec     ax
        mov     word ptr cs:solid_plane_back+2, ax
        mov     ax, word ptr [si + 2]
        mov     word ptr cs:solid_rows+1, ax
        mov     al, byte ptr [si + 7]
        mov     byte ptr cs:solid_see_through+1, al
        mov     dx, bx
        shr     dx, 1
        add     si, 7
        inc     si
solid_column:
        push    si
solid_column_size:
        add     dx, 3cdfh
solid_column_again:
        cmp     dx, bx
        jb      solid_column_end
        sub     dx, bx
        push    dx
        push    si
        push    di
        mov     dx, bx
        shr     dx, 1
        push    cx
        push    dx
        mov     dx, 3c4h
solid_to_plane:
        mov     ax, 3cdfh
        out     dx, ax
        pop     dx
solid_rows:
        mov     cx, 3cdfh
solid_row:
        add     dx, 3cdfh
        cmp     dx, bx
        jb      solid_row_step
solid_see_through:
        mov     ah, 0dfh
        mov     al, byte ptr [si]
solid_point:
        cmp     ah, al
        je      solid_point_skip
        mov     byte ptr es:[di], al
solid_point_skip:
        add     di, 50h
        sub     dx, bx
        cmp     dx, bx
        jae     solid_point
solid_row_step:
        add     si, 3cdfh
        loop    solid_row
        pop     cx
        pop     di
        pop     si
        pop     dx
        mov     al, byte ptr cs:solid_to_plane+2
        shl     al, 1
        and     al, 0fh
        jne     solid_to_plane_keep
        mov     al, 1
        inc     di
solid_to_plane_keep:
        mov     byte ptr cs:solid_to_plane+2, al
        jmp     short solid_column_again
solid_column_end:
        pop     si
solid_plane_step:
        add     si, 3cdfh
solid_from_plane:
        mov     al, 0dfh
        shl     al, 1
        and     al, 0fh
        jne     solid_from_plane_keep
        mov     al, 1
solid_plane_back:
        sub     si, 3cdfh
solid_from_plane_keep:
        mov     byte ptr cs:solid_from_plane+1, al
        loop    solid_column
        mov     ax, 0ff02h
        mov     dx, 3c4h
        out     dx, ax
        pop     di
        pop     es
        pop     si
        pop     ds
        mov     sp, bp
        pop     bp
        ret
_sprites_draw_solid endp

; Copies a table of 256 colors.
; CODE.2 122e:05a4 sprite_colors_set
        public _sprite_colors_set
_sprite_colors_set proc far
        push    bp
        mov     bp, sp
        push    es
        push    di
        push    ds
        push    si
        push    cs
        pop     es
        mov     di, offset sprite_colors
        lds     si, dword ptr [bp + 6]
        mov     cx, 80h
        rep movsw
        pop     si
        pop     ds
        pop     di
        pop     es
        mov     sp, bp
        pop     bp
        ret
_sprite_colors_set endp
sprite_colors label byte
n = 0
        rept 256
        db n
n = n + 1
        endm

; (to, value, size)
; CODE.2 122e:06c0 memory_fill_far
        public _memory_fill_far
_memory_fill_far proc far
        push    bp
        mov     bp, sp
        push    si
        push    di
        push    es
        push    di
        les     di, dword ptr [bp + 6]
        mov     al, byte ptr [bp + 0ah]
        mov     ah, al
        mov     cx, word ptr [bp + 0ch]
        clc
        rcr     cx, 1
        rep stosw
        rcl     cx, 1
        rep stosb
        pop     di
        pop     es
        pop     di
        pop     si
        pop     bp
        ret
_memory_fill_far endp

; (to, from, size)
; CODE.2 122e:06e1 memory_copy_far
        public _memory_copy_far
_memory_copy_far proc far
        push    bp
        mov     bp, sp
        push    si
        push    di
        push    ds
        push    es
        push    di
        push    si
        les     di, dword ptr [bp + 6]
        lds     si, dword ptr [bp + 0ah]
        mov     cx, word ptr [bp + 0eh]
        rep movsb
        pop     si
        pop     di
        pop     es
        pop     ds
        pop     di
        pop     si
        pop     bp
        ret
_memory_copy_far endp
ENGINE_TEXT ends
        end
