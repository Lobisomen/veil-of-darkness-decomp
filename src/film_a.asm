; Draws one picture of the film: only the points that change, column by column.
; (page)
dgroup  group _DATA
_DATA   segment word public 'DATA'
        extrn   _intro_buffer:word
film_unused dw 4 dup (0)                ; only the space is known
_DATA   ends
_TEXT   segment para public 'CODE'
        assume  cs:_TEXT, ds:dgroup
page_segments dw 0a000h, 0a800h

; CODE.1 0000:0214 film_draw
        public  _film_draw
_film_draw proc far
        push    bp
        mov     bp, sp
        sub     sp, 8
        push    es
        push    ds
        push    si
        push    di
        mov     ax, word ptr _intro_buffer + 2
        mov     ds, ax
        mov     si, 4
        mov     ax, word ptr [si + 2]
        mov     word ptr [bp - 4], ax
        mov     ax, word ptr [si + 4]
        mov     word ptr [bp - 6], ax
        add     si, 6
        mov     bx, word ptr [bp + 6]
        shl     bx, 1
        mov     ax, word ptr cs:page_segments[bx]
        mov     es, ax
        mov     ax, word ptr [bp - 6]
        and     ax, 3
        mov     cx, ax
        mov     ah, 11h
        shl     ah, cl
        mov     al, 2
        mov     dx, 3c4h
        out     dx, ax
        mov     word ptr [bp - 8], ax
        mov     ax, word ptr [bp - 6]
        shr     ax, 1
        shr     ax, 1
        mov     word ptr [bp - 6], ax
film_column:
        push    si
        mov     si, word ptr [si]
film_piece:
        mov     ax, word ptr [si]
        cmp     ax, 0
        jz      film_column_end
        mov     cx, ax
        mov     ax, word ptr [si + 2]
        mov     bx, 50h
        mul     bx
        add     ax, word ptr [bp - 6]
        add     ax, 1180h
        mov     di, ax
        mov     bx, word ptr [si + 4]
film_point:
        mov     al, byte ptr [bx]
        mov     byte ptr es:[di], al
        add     di, 50h
        inc     bx
        loop    film_point
        add     si, 6
        jmp     short film_piece
film_column_end:
        pop     si
        add     si, 2
        mov     ax, word ptr [bp - 8]
        rol     ah, 1
        adc     word ptr [bp - 6], 0
        mov     dx, 3c4h
        out     dx, ax
        mov     word ptr [bp - 8], ax
        dec     word ptr [bp - 4]
        jnz     film_column
        mov     ah, 0fh
        mov     dx, 3c4h
        out     dx, ax
        pop     di
        pop     si
        pop     ds
        pop     es
        mov     sp, bp
        pop     bp
        ret
_film_draw endp
_TEXT   ends
        end
