`timescale 1ns / 1ps

module test_RV_custom;

reg CLK = 1'b0;
reg RESET = 1'b1;
reg [31:0] Instr;
reg [31:0] ReadData_in;
wire MemRead;
wire [3:0] MemWrite_out;
wire [31:0] PC;
wire [31:0] ALUResult;
wire [31:0] WriteData_out;

reg [31:0] prog [0:31];
reg [31:0] mem  [0:255];
integer i;

RV #(.PC_INIT(32'd0)) dut (
    .CLK(CLK),
    .RESET(RESET),
    .Instr(Instr),
    .ReadData_in(ReadData_in),
    .MemRead(MemRead),
    .MemWrite_out(MemWrite_out),
    .PC(PC),
    .ALUResult(ALUResult),
    .WriteData_out(WriteData_out)
);

function [31:0] enc_addi;
    input [4:0] rd;
    input [4:0] rs1;
    input integer imm;
    begin
        enc_addi = {imm[11:0], rs1, 3'b000, rd, 7'b0010011};
    end
endfunction

function [31:0] enc_vec;
    input [6:0] funct7;
    input [4:0] rd;
    input [4:0] rs1;
    input [4:0] rs2;
    begin
        enc_vec = {funct7, rs2, rs1, 3'b000, rd, 7'b0001011};
    end
endfunction

function [31:0] enc_mzero;
    input [2:0] md;
    begin
        enc_mzero = {5'b11111, 2'b00, 5'd0, 5'd0, 3'b000, 2'b00, md, 7'b0101011};
    end
endfunction

function [31:0] enc_mld_w;
    input [2:0] md;
    input [4:0] rs1;
    input [4:0] rs2;
    begin
        enc_mld_w = {5'b00000, 2'b00, rs2, rs1, 3'b000, 2'b10, md, 7'b0101011};
    end
endfunction

function [31:0] enc_mst_w;
    input [2:0] ms;
    input [4:0] rs1;
    input [4:0] rs2;
    begin
        enc_mst_w = {5'b00001, 2'b10, rs2, rs1, 3'b000, 2'b10, ms, 7'b0101011};
    end
endfunction

function [31:0] enc_mmasa_w;
    input [2:0] md;
    input [2:0] ms1;
    input [2:0] ms2;
    begin
        enc_mmasa_w = {5'b11110, 2'b00, 1'b0, ms2, ms1, md, 3'b000, 2'b10, 3'b000, 7'b0101011};
    end
endfunction

always #5 CLK = ~CLK;

always @(*) begin
    Instr = prog[PC[6:2]];
end

always @(*) begin
    ReadData_in = mem[ALUResult[9:2]];
end

always @(posedge CLK) begin
    if (|MemWrite_out)
        mem[ALUResult[9:2]] <= WriteData_out;
end

initial begin
    for (i = 0; i < 32; i = i + 1)
        prog[i] = 32'h00000013;

    for (i = 0; i < 256; i = i + 1)
        mem[i] = 32'd0;

    prog[0] = enc_vec(7'h00, 5'd3, 5'd1, 5'd2); // V
    prog[1] = enc_vec(7'h01, 5'd6, 5'd4, 5'd5); // VR
    prog[2] = enc_vec(7'h02, 5'd7, 5'd2, 5'd1); // VCOM
    prog[3] = enc_vec(7'h03, 5'd9, 5'd1, 5'd2); // CONV3
    prog[4] = enc_vec(7'h04, 5'd8, 5'd1, 5'd2); // MUL3
    prog[5] = enc_mzero(3'd0);
    prog[6] = enc_mld_w(3'd1, 5'd10, 5'd11);
    prog[7] = enc_mld_w(3'd2, 5'd12, 5'd13);
    prog[8] = enc_mmasa_w(3'd0, 3'd1, 3'd2);
    prog[9] = enc_mst_w(3'd0, 5'd14, 5'd15);
    prog[10] = enc_addi(5'd0, 5'd0, 0);

    mem[0]  = 32'd1;  mem[1]  = 32'd2;  mem[2]  = 32'd3;  mem[3]  = 32'd4;
    mem[4]  = 32'd5;  mem[5]  = 32'd6;  mem[6]  = 32'd7;  mem[7]  = 32'd8;
    mem[8]  = 32'd9;  mem[9]  = 32'd10; mem[10] = 32'd11; mem[11] = 32'd12;
    mem[12] = 32'd13; mem[13] = 32'd14; mem[14] = 32'd15; mem[15] = 32'd16;

    mem[16] = 32'd1;  mem[17] = 32'd0;  mem[18] = 32'd0;  mem[19] = 32'd0;
    mem[20] = 32'd0;  mem[21] = 32'd1;  mem[22] = 32'd0;  mem[23] = 32'd0;
    mem[24] = 32'd0;  mem[25] = 32'd0;  mem[26] = 32'd1;  mem[27] = 32'd0;
    mem[28] = 32'd0;  mem[29] = 32'd0;  mem[30] = 32'd0;  mem[31] = 32'd1;

    #12 RESET = 1'b0;
    #1;
    dut.regs[1]  = 32'h01020304;
    dut.regs[2]  = 32'h05060708;
    dut.regs[4]  = 32'h07050301;
    dut.regs[5]  = 32'h01050903;
    dut.regs[10] = 32'd0;
    dut.regs[11] = 32'd16;
    dut.regs[12] = 32'd64;
    dut.regs[13] = 32'd16;
    dut.regs[14] = 32'd128;
    dut.regs[15] = 32'd16;

    repeat (80) @(posedge CLK);

    if (dut.regs[3] !== 32'h06080A0C) begin
        $display("FAIL: V result = %h", dut.regs[3]);
        $fatal;
    end
    if (dut.regs[6] !== 32'h06000602) begin
        $display("FAIL: VR result = %h", dut.regs[6]);
        $fatal;
    end
    if (dut.regs[7] !== 32'hFFFFFFFF) begin
        $display("FAIL: VCOM result = %h", dut.regs[7]);
        $fatal;
    end
    if (dut.regs[9] !== 32'd61) begin
        $display("FAIL: CONV3 result = %0d", dut.regs[9]);
        $fatal;
    end
    if (dut.regs[8] !== 32'd65) begin
        $display("FAIL: MUL3 result = %0d", dut.regs[8]);
        $fatal;
    end

    for (i = 0; i < 16; i = i + 1) begin
        if (mem[32 + i] !== (i + 1)) begin
            $display("FAIL: matrix store word %0d = %0d", i, mem[32 + i]);
            $fatal;
        end
    end

    $display("PASS: custom vector instructions and systolic matrix path verified.");
    $finish;
end

endmodule
