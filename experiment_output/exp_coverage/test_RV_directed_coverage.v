`timescale 1ns / 1ps

module test_RV_directed_coverage;

reg CLK = 1'b0;
reg RESET = 1'b1;
reg [31:0] Instr = 32'h00000013;
reg [31:0] ReadData_in;
wire MemRead;
wire [3:0] MemWrite_out;
wire [31:0] PC;
wire [31:0] ALUResult;
wire [31:0] WriteData_out;

reg [31:0] mem [0:255];
integer i;

reg [6:0] vec_op;
reg [31:0] vec_a;
reg [31:0] vec_b;
wire [31:0] vec_result;

reg [1:0] sa_mode;
reg [511:0] sa_acc_flat;
reg [511:0] sa_a_flat;
reg [511:0] sa_b_flat;
wire [511:0] sa_out_flat;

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

PackedValueVectorUnit vec_unit (
    .op(vec_op),
    .a(vec_a),
    .b(vec_b),
    .result(vec_result)
);

SystolicArray4x4Int sa_unit (
    .mode(sa_mode),
    .mat_acc_flat(sa_acc_flat),
    .mat_a_flat(sa_a_flat),
    .mat_b_flat(sa_b_flat),
    .mat_out_flat(sa_out_flat)
);

always #5 CLK = ~CLK;

always @(*) begin
    ReadData_in = mem[ALUResult[9:2]];
end

always @(posedge CLK) begin
    if (|MemWrite_out)
        mem[ALUResult[9:2]] <= WriteData_out;
end

function [31:0] enc_lui;
    input [4:0] rd;
    input [19:0] imm20;
    begin
        enc_lui = {imm20, rd, 7'b0110111};
    end
endfunction

function [31:0] enc_auipc;
    input [4:0] rd;
    input [19:0] imm20;
    begin
        enc_auipc = {imm20, rd, 7'b0010111};
    end
endfunction

function [31:0] enc_jal;
    input [4:0] rd;
    input integer imm;
    begin
        enc_jal = {imm[20], imm[10:1], imm[11], imm[19:12], rd, 7'b1101111};
    end
endfunction

function [31:0] enc_jalr;
    input [4:0] rd;
    input [4:0] rs1;
    input integer imm;
    begin
        enc_jalr = {imm[11:0], rs1, 3'b000, rd, 7'b1100111};
    end
endfunction

function [31:0] enc_branch;
    input [2:0] funct3;
    input [4:0] rs1;
    input [4:0] rs2;
    input integer imm;
    begin
        enc_branch = {imm[12], imm[10:5], rs2, rs1, funct3, imm[4:1], imm[11], 7'b1100011};
    end
endfunction

function [31:0] enc_load;
    input [4:0] rd;
    input [4:0] rs1;
    input integer imm;
    begin
        enc_load = {imm[11:0], rs1, 3'b010, rd, 7'b0000011};
    end
endfunction

function [31:0] enc_store;
    input [4:0] rs2;
    input [4:0] rs1;
    input integer imm;
    begin
        enc_store = {imm[11:5], rs2, rs1, 3'b010, imm[4:0], 7'b0100011};
    end
endfunction

function [31:0] enc_opimm;
    input [2:0] funct3;
    input [4:0] rd;
    input [4:0] rs1;
    input integer imm;
    begin
        enc_opimm = {imm[11:0], rs1, funct3, rd, 7'b0010011};
    end
endfunction

function [31:0] enc_shiftimm;
    input [2:0] funct3;
    input [6:0] funct7;
    input [4:0] rd;
    input [4:0] rs1;
    input [4:0] shamt;
    begin
        enc_shiftimm = {funct7, shamt, rs1, funct3, rd, 7'b0010011};
    end
endfunction

function [31:0] enc_op;
    input [2:0] funct3;
    input [6:0] funct7;
    input [4:0] rd;
    input [4:0] rs1;
    input [4:0] rs2;
    begin
        enc_op = {funct7, rs2, rs1, funct3, rd, 7'b0110011};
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

function [31:0] enc_mmasa_h;
    input [2:0] md;
    input [2:0] ms1;
    input [2:0] ms2;
    begin
        enc_mmasa_h = {5'b11100, 2'b00, 1'b0, ms2, ms1, md, 3'b000, 2'b01, 3'b000, 7'b0101011};
    end
endfunction

function [31:0] enc_matrix_invalid;
    begin
        enc_matrix_invalid = {5'b00111, 2'b00, 5'd0, 5'd0, 3'b000, 2'b11, 3'd0, 7'b0101011};
    end
endfunction

task issue;
    input [31:0] insn;
    begin
        Instr = insn;
        #1;
        @(posedge CLK);
        #1;
        Instr = 32'h00000013;
        #1;
    end
endtask

task check32;
    input [31:0] got;
    input [31:0] expected;
    input [31:0] tag;
    begin
        if (got !== expected) begin
            $display("FAIL tag=%0d got=%h expected=%h", tag, got, expected);
            $fatal;
        end
    end
endtask

initial begin
    for (i = 0; i < 256; i = i + 1)
        mem[i] = 32'd0;

    vec_op = 7'd0;
    vec_a = 32'd0;
    vec_b = 32'd0;
    sa_mode = 2'b00;
    sa_acc_flat = 512'd0;
    sa_a_flat = 512'd0;
    sa_b_flat = 512'd0;

    #12 RESET = 1'b0;
    #1;

    issue(32'hFFFFFFFF);
    issue(enc_vec(7'h7F, 5'd1, 5'd2, 5'd3));
    dut.regs[2] = 32'h01020304;
    dut.regs[3] = 32'h05060708;
    issue(enc_vec(7'h04, 5'd4, 5'd2, 5'd3));
    check32(dut.regs[4], 32'd65, 32'd13);

    issue(enc_lui(5'd1, 20'h12345));
    check32(dut.regs[1], 32'h12345000, 32'd1);

    issue(enc_auipc(5'd2, 20'h00010));
    issue(enc_jal(5'd3, 4));
    dut.regs[4] = 32'd24;
    issue(enc_jalr(5'd5, 5'd4, 8));

    dut.regs[6] = 32'd1;
    dut.regs[7] = 32'd2;
    issue(enc_branch(3'b000, 5'd6, 5'd6, 4));
    issue(enc_branch(3'b001, 5'd6, 5'd7, 4));
    issue(enc_branch(3'b100, 5'd6, 5'd7, 4));
    issue(enc_branch(3'b101, 5'd7, 5'd6, 4));
    issue(enc_branch(3'b110, 5'd6, 5'd7, 4));
    issue(enc_branch(3'b111, 5'd7, 5'd6, 4));
    issue(enc_branch(3'b010, 5'd6, 5'd7, 4));

    dut.regs[8] = 32'd0;
    mem[1] = 32'hA5A55A5A;
    issue(enc_load(5'd9, 5'd8, 4));
    check32(dut.regs[9], 32'hA5A55A5A, 32'd2);
    dut.regs[10] = 32'hCAFEBABE;
    issue(enc_store(5'd10, 5'd8, 8));
    check32(mem[2], 32'hCAFEBABE, 32'd3);

    dut.regs[11] = 32'h80000010;
    issue(enc_opimm(3'b000, 5'd12, 5'd11, 5));
    issue(enc_opimm(3'b010, 5'd13, 5'd11, 5));
    issue(enc_opimm(3'b011, 5'd14, 5'd11, 5));
    issue(enc_opimm(3'b100, 5'd15, 5'd11, 32'h0AA));
    issue(enc_opimm(3'b110, 5'd16, 5'd11, 32'h055));
    issue(enc_opimm(3'b111, 5'd17, 5'd11, 32'h0FF));
    issue(enc_shiftimm(3'b001, 7'b0000000, 5'd18, 5'd11, 5'd1));
    issue(enc_shiftimm(3'b101, 7'b0000000, 5'd19, 5'd11, 5'd1));
    issue(enc_shiftimm(3'b101, 7'b0100000, 5'd20, 5'd11, 5'd1));

    dut.regs[21] = 32'h80000010;
    dut.regs[22] = 32'd4;
    issue(enc_op(3'b000, 7'b0000000, 5'd23, 5'd21, 5'd22));
    issue(enc_op(3'b000, 7'b0100000, 5'd24, 5'd21, 5'd22));
    issue(enc_op(3'b001, 7'b0000000, 5'd25, 5'd21, 5'd22));
    issue(enc_op(3'b010, 7'b0000000, 5'd26, 5'd21, 5'd22));
    issue(enc_op(3'b011, 7'b0000000, 5'd27, 5'd21, 5'd22));
    issue(enc_op(3'b100, 7'b0000000, 5'd28, 5'd21, 5'd22));
    issue(enc_op(3'b101, 7'b0000000, 5'd29, 5'd21, 5'd22));
    issue(enc_op(3'b101, 7'b0100000, 5'd30, 5'd21, 5'd22));
    issue(enc_op(3'b110, 7'b0000000, 5'd31, 5'd21, 5'd22));
    issue(enc_op(3'b111, 7'b0000000, 5'd12, 5'd21, 5'd22));

    for (i = 0; i < 128; i = i + 1)
        dut.mrf[i] = 32'd0;
    for (i = 0; i < 16; i = i + 1)
        mem[40 + i] = i + 1;
    mem[56] = 32'd1;  mem[57] = 32'd0;  mem[58] = 32'd0;  mem[59] = 32'd0;
    mem[60] = 32'd0;  mem[61] = 32'd1;  mem[62] = 32'd0;  mem[63] = 32'd0;
    mem[64] = 32'd0;  mem[65] = 32'd0;  mem[66] = 32'd1;  mem[67] = 32'd0;
    mem[68] = 32'd0;  mem[69] = 32'd0;  mem[70] = 32'd0;  mem[71] = 32'd1;
    dut.regs[13] = 32'd160;
    dut.regs[14] = 32'd16;
    dut.regs[15] = 32'd224;
    dut.regs[16] = 32'd16;
    dut.regs[17] = 32'd320;
    dut.regs[18] = 32'd16;
    issue(enc_mzero(3'd0));
    issue(enc_mld_w(3'd1, 5'd13, 5'd14));
    repeat (20) @(posedge CLK);
    #1;
    issue(enc_mld_w(3'd2, 5'd15, 5'd16));
    repeat (20) @(posedge CLK);
    #1;
    issue(enc_mmasa_w(3'd0, 3'd1, 3'd2));
    issue(enc_mst_w(3'd0, 5'd17, 5'd18));
    repeat (20) @(posedge CLK);
    #1;
    for (i = 0; i < 16; i = i + 1)
        check32(mem[80 + i], i + 1, 32'd100 + i);

    for (i = 0; i < 128; i = i + 1)
        dut.mrf[i] = 32'd0;
    dut.mrf[0] = 32'd5;
    for (i = 0; i < 4; i = i + 1) begin
        dut.mrf[16 + i] = {16'd2, 16'd1};
        dut.mrf[32 + i] = {16'd4, 16'd3};
    end
    issue(enc_mmasa_h(3'd0, 3'd1, 3'd2));
    check32(dut.mrf[0], 32'd49, 32'd4);
    issue(enc_matrix_invalid());

    vec_op = 7'h00; vec_a = 32'h7F80FF01; vec_b = 32'h010180FF; #1;
    check32(vec_result, 32'h80817F00, 32'd5);
    vec_op = 7'h01; vec_a = 32'h807F00FF; vec_b = 32'h7F80FF01; #1;
    check32(vec_result, 32'hFFFF0102, 32'd6);
    vec_op = 7'h02; vec_a = 32'h7F8000FF; vec_b = 32'h807FFFFF; #1;
    check32(vec_result, 32'hFF00FF00, 32'd7);
    vec_op = 7'h03; vec_a = 32'h00010203; vec_b = 32'h00040506; #1;
    check32(vec_result, 32'd28, 32'd8);
    vec_op = 7'h04; vec_a = 32'h00FE0203; vec_b = 32'h00040506; #1;
    check32(vec_result, 32'd20, 32'd9);

    sa_acc_flat = 512'd0; sa_a_flat = 512'd0; sa_b_flat = 512'd0;
    sa_mode = 2'b10;
    sa_acc_flat[31:0] = 32'h7FFFFFFF;
    sa_a_flat[31:0] = 32'd1;
    sa_b_flat[31:0] = 32'd1;
    #1;
    check32(sa_out_flat[31:0], 32'h80000000, 32'd10);

    sa_acc_flat = 512'd0; sa_a_flat = 512'd0; sa_b_flat = 512'd0;
    sa_mode = 2'b01;
    sa_acc_flat[31:0] = 32'd1;
    sa_a_flat[31:0] = {16'h8000, 16'h7FFF};
    sa_b_flat[31:0] = {16'h0002, 16'h0002};
    #1;
    check32(sa_out_flat[31:0], 32'hFFFFFFFF, 32'd11);

    sa_acc_flat = 512'd0; sa_a_flat = 512'd0; sa_b_flat = 512'd0;
    sa_mode = 2'b00;
    sa_a_flat[31:0] = {8'h80, 8'h7F, 8'h01, 8'hFF};
    sa_b_flat[31:0] = 32'h01010101;
    #1;
    check32(sa_out_flat[31:0], 32'hFFFFFFFF, 32'd12);

    $display("PASS: directed coverage and numeric wraparound consistency checks passed.");
    $finish;
end

endmodule
