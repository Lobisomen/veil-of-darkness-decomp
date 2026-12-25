; Copies a page of the screen through a mask: every point belongs to one bit of the mask (VGA, write mode 1).
; (from page, to page, mask)
dgroup  group _DATA
_DATA   segment word public 'DATA'
_DATA   ends
_TEXT   segment byte public 'CODE'
        assume  cs:_TEXT, ds:dgroup

; CODE.2 0000:0207 stencil_put
        public  _stencil_put
_stencil_put proc far
        push    bp
        mov     bp, sp
        sub     sp, 4
        push    es
        push    di
        push    ds
        push    si
        lds     si, dword ptr [bp + 0ah]
        mov     ax, 400h
        mov     bx, word ptr [bp + 6]
        mul     bx
        add     ax, 0a000h
        mov     word ptr [bp - 2], ax
        mov     word ptr [bp - 4], 0
        mov     ax, 400h
        mov     bx, word ptr [bp + 8]
        mul     bx
        add     ax, 0a000h
        mov     es, ax
        mov     di, 0
        mov     dx, 3ceh
        mov     ax, 4105h
        out     dx, ax
        mov     dx, 3c4h
        mov     bx, 0c8h
stencil_row:
        mov     cx, 50h
stencil_byte:
        lds     si, dword ptr [bp + 0ah]
        mov     al, byte ptr [si]
        shr     al, 1
        shr     al, 1
        shr     al, 1
        shr     al, 1
        xchg    al, ah
        mov     al, 2
        out     dx, ax
        lds     si, dword ptr [bp - 4]
        movsb
        inc     word ptr [bp - 4]
        dec     cx
        jz      stencil_row_end
        lds     si, dword ptr [bp + 0ah]
        mov     al, byte ptr [si]
        and     al, 0fh
        xchg    al, ah
        mov     al, 2
        out     dx, ax
        lds     si, dword ptr [bp - 4]
        movsb
        inc     word ptr [bp + 0ah]
        inc     word ptr [bp - 4]
        loop    stencil_byte
stencil_row_end:
        dec     bx
        jnz     stencil_row
        mov     ax, 0f02h
        out     dx, ax
        mov     dx, 3ceh
        mov     ax, 4005h
        out     dx, ax
        pop     si
        pop     ds
        pop     di
        pop     es
        mov     sp, bp
        pop     bp
        ret
_stencil_put endp
_TEXT   ends
        end
