bits 64
default rel

section .data

section .text
    global Addition
    global Subtract
    global Multiply
    global Divide
    global Main
    
Addition:
    ; rcx (Arguement 1) 
    ; rdx (Arguement 2)
    
    mov rax, rcx    ; Move the data in rcx register to rax
    add rax, rdx    ; Add rdx to rax
    
Subtract:
    ; rcx (Arguement 1) 
    ; rdx (Arguement 2)
    
    mov rax, rcx    ; Move the data in rcx register to rax
    sub rax, rdx    ; Add rdx to rax
    
Multiply:
    ; rcx (Arguement 1) 
    ; rdx (Arguement 2)
    
    mov rax, rcx    ; Move the data in rcx register to rax
    imul rax, rdx    ; Add rdx to rax
    
FloorDivide:
    ; rcx (Arguement 1 - Dividend) 
    ; rdx (Arguement 2 - Divisor)
    
    mov rax, rcx    ; Move rcx to rax (rax is the dividend)
    mov rcx, rdx    ; Move rdx to rcx (rcx is the divisor)
    xor edx, edx    ; Clear rdx which holds the remainder
    div rcx         ; Divide rax by rcx (rax / rcx)
    xor edx, edx    ; Clear rdx again because we don't need the remainder
