; Drawing of sprites in assembly. It keeps its addresses in the code segment, behind the routine.
dgroup  group _DATA
_DATA   segment word public 'DATA'
_DATA   ends
ENGINE_TEXT segment word public 'CODE'
        assume cs:ENGINE_TEXT, ds:dgroup

; Draws a picture in another size. from, to: four far addresses each, one for every VGA plane.
; (from, to, part, whole, rows, turned, from_width, to_width, size)
; CODE.2 122e:0214 sprite_scale_draw
        public _sprite_scale_draw
_sprite_scale_draw proc far
        push    bp
        mov     bp, sp
        sub     sp, 4
        push    ds
        push    si
        push    es
        push    di
        les     di, dword ptr [bp + 6]
        mov     cx, 4
        xor     bx, bx
scale_from_copy:
        mov     ax, word ptr es:[bx + di]
        shr     bx, 1
        mov     word ptr cs:scale_from[bx], ax
        shl     bx, 1
        add     bx, 4
        loop    scale_from_copy
        les     di, dword ptr [bp + 0ah]
        mov     cx, 4
        xor     bx, bx
scale_to_copy:
        mov     ax, word ptr es:[bx + di]
        shr     bx, 1
        mov     word ptr cs:scale_to[bx], ax
        shl     bx, 1
        add     bx, 4
        loop    scale_to_copy
        les     di, dword ptr [bp + 0ah]
        les     di, dword ptr es:[di]
        lds     si, dword ptr [bp + 6]
        lds     si, dword ptr [si]
        mov     word ptr [bp - 4], 0
        mov     word ptr [bp - 2], 0
        mov     dx, word ptr [bp + 10h]
        shr     dx, 1
scale_row:
        push    word ptr [bp - 2]
        add     dx, word ptr [bp + 0eh]
scale_row_again:
        cmp     dx, word ptr [bp + 10h]
        jb      scale_row_end
        push    word ptr [bp - 4]
        sub     dx, word ptr [bp + 10h]
        push    dx
        mov     dx, word ptr [bp + 0eh]
        shr     dx, 1
        mov     cx, word ptr [bp + 16h]
scale_column:
        add     dx, word ptr [bp + 0eh]
        cmp     dx, word ptr [bp + 10h]
        jb      scale_column_end
        mov     bx, word ptr [bp - 2]
        and     bx, 3
        shl     bx, 1
        mov     si, word ptr cs:scale_from[bx]
        mov     bx, word ptr [bp - 2]
        shr     bx, 1
        shr     bx, 1
        mov     al, byte ptr [bx + si]
scale_point:
        mov     bx, word ptr [bp - 4]
        and     bx, 3
        shl     bx, 1
        mov     di, word ptr cs:scale_to[bx]
        mov     bx, word ptr [bp - 4]
        shr     bx, 1
        shr     bx, 1
        mov     byte ptr es:[bx + di], al
        inc     word ptr [bp - 4]
        sub     dx, word ptr [bp + 10h]
        cmp     dx, word ptr [bp + 10h]
        jae     scale_point
scale_column_end:
        inc     word ptr [bp - 2]
        loop    scale_column
        pop     dx
        pop     ax
        add     ax, word ptr [bp + 18h]
        mov     word ptr [bp - 4], ax
        pop     word ptr [bp - 2]
        push    word ptr [bp - 2]
        jmp     short scale_row_again
scale_row_end:
        pop     word ptr [bp - 2]
        test    word ptr [bp + 14h], 1
        je      scale_not_turned
        mov     ax, word ptr [bp + 1ah]
        add     word ptr cs:scale_from, ax
        add     word ptr cs:scale_from+2, ax
        add     word ptr cs:scale_from+4, ax
        add     word ptr cs:scale_from+6, ax
        mov     word ptr [bp - 2], 0
        dec     word ptr [bp + 12h]
        je      scale_end
        jmp     near ptr scale_row
scale_not_turned:
        mov     ax, word ptr [bp + 16h]
        add     word ptr [bp - 2], ax
        dec     word ptr [bp + 12h]
        je      scale_end
        jmp     near ptr scale_row
scale_end:
        pop     di
        pop     es
        pop     si
        pop     ds
        mov     sp, bp
        pop     bp
        ret
_sprite_scale_draw endp
scale_from dw 4 dup (0)
scale_to dw 4 dup (0)
ENGINE_TEXT ends
        end
