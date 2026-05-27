`timescale 1ns / 1ps
/*
----------------------------------------------------------------------------------
-- Company: NUS
-- Engineer: (c) Rajesh Panicker / modified by Codex
--
-- Module Name: RV
-- Description:
--   Single-cycle RV32I core with two custom extensions:
--   1) Lightweight packed-SIMD value/vector instructions on CUSTOM-0.
--   2) A quadrilatero-style 4x4 matrix extension on CUSTOM-1 with a
--      dedicated systolic-array compute block and matrix register file.
--
-- Notes:
--   - Packed-SIMD instructions reuse x-registers as vector containers.
--   - Matrix instructions implement 8 matrix registers m0-m7, 4x4 x 32-bit.
--   - Integer matrix MMAC modes implemented: int8, int16, int32 accumulate to int32.
--   - FP32 / CORE-V-X-IF / OBI level integration are not implemented in this lab core.
----------------------------------------------------------------------------------
*/

module RV #(
    parameter PC_INIT = 32'h00400000
)(
    input CLK,
    input RESET,
    input [31:0] Instr,
    input [31:0] ReadData_in,
    output reg MemRead,
    output reg [3:0] MemWrite_out,
    output reg [31:0] PC,
    output reg [31:0] ALUResult,
    output reg [31:0] WriteData_out
);

localparam OPCODE_LUI      = 7'b0110111;
localparam OPCODE_AUIPC    = 7'b0010111;
localparam OPCODE_JAL      = 7'b1101111;
localparam OPCODE_JALR     = 7'b1100111;
localparam OPCODE_BRANCH   = 7'b1100011;
localparam OPCODE_LOAD     = 7'b0000011;
localparam OPCODE_STORE    = 7'b0100011;
localparam OPCODE_OP_IMM   = 7'b0010011;
localparam OPCODE_OP       = 7'b0110011;
localparam OPCODE_CUSTOM0   = 7'b0001011; // CUSTOM-0
localparam OPCODE_CUSTOM1   = 7'b0101011; // CUSTOM-1

localparam MAT_IDLE        = 2'b00;
localparam MAT_LOAD        = 2'b01;
localparam MAT_STORE       = 2'b10;

localparam VEC_ADD8           = 7'b0000000;
localparam VEC_ABSDIFF          = 7'b0000001;
localparam VEC_CMPGT        = 7'b0000010;
localparam VEC_DOT3R       = 7'b0000011;
localparam VEC_DOT3F        = 7'b0000100;

localparam STACK_INIT      = 32'h100101FC;

reg [31:0] regs [0:31];
reg [31:0] mrf [0:127];

reg [1:0]  mat_state;
reg [2:0]  mat_reg_id;
reg [31:0] mat_base;
reg [31:0] mat_stride;
reg [3:0]  mat_index;

reg        scalar_reg_write;
reg [4:0]  scalar_rd;
reg [31:0] scalar_wd;
reg [31:0] next_pc;
reg        branch_taken;

reg [511:0] sa_acc_flat;
reg [511:0] sa_a_flat;
reg [511:0] sa_b_flat;
reg [1:0]   sa_mode;

integer e;
integer pack_idx;

wire [6:0] opcode = Instr[6:0];
wire [2:0] funct3 = Instr[14:12];
wire [6:0] funct7 = Instr[31:25];
wire [4:0] rs1    = Instr[19:15];
wire [4:0] rs2    = Instr[24:20];
wire [4:0] rd     = Instr[11:7];

wire [31:0] rs1_data = (rs1 == 5'd0) ? 32'd0 : regs[rs1];
wire [31:0] rs2_data = (rs2 == 5'd0) ? 32'd0 : regs[rs2];

wire [31:0] imm_i = {{20{Instr[31]}}, Instr[31:20]};
wire [31:0] imm_s = {{20{Instr[31]}}, Instr[31:25], Instr[11:7]};
wire [31:0] imm_b = {{19{Instr[31]}}, Instr[31], Instr[7], Instr[30:25], Instr[11:8], 1'b0};
wire [31:0] imm_u = {Instr[31:12], 12'b0};
wire [31:0] imm_j = {{11{Instr[31]}}, Instr[31], Instr[19:12], Instr[20], Instr[30:21], 1'b0};

`ifdef PACKED_VEC
wire is_vector_instr = (opcode == OPCODE_CUSTOM0) && (funct3 == 3'b000);
`else
wire is_vector_instr = 1'b0;
`endif
`ifdef MATRIX_EXT
wire is_matrix_instr = (opcode == OPCODE_CUSTOM1) && (funct3 == 3'b000);
`else
wire is_matrix_instr = 1'b0;
`endif
wire [31:0] vec_result;

wire [4:0] matrix_major = Instr[31:27];
wire [1:0] matrix_low   = Instr[11:10];
wire [2:0] matrix_reg   = Instr[9:7];
wire [6:0] matrix_reg_base = {matrix_reg, 4'b0000};

wire [6:0] mat_acc_base = {Instr[17:15], 4'b0000};
wire [6:0] mat_a_base   = {Instr[20:18], 4'b0000};
wire [6:0] mat_b_base   = {Instr[23:21], 4'b0000};

wire [1:0] mat_row = mat_index[3:2];
wire [1:0] mat_col = mat_index[1:0];
wire [31:0] mat_addr = mat_base + (mat_row * mat_stride) + {28'd0, mat_col, 2'b00};
wire [6:0] mat_flat_index = {mat_reg_id, mat_index};
wire [511:0] sa_out_flat;

`ifdef PACKED_VEC
PackedValueVectorUnit value_vector_unit (
    .op(funct7),
    .a(rs1_data),
    .b(rs2_data),
    .result(vec_result)
);
`else
assign vec_result = 32'd0;
`endif

`ifdef MATRIX_EXT
SystolicArray4x4Int systolic_array_unit (
    .mode(sa_mode),
    .mat_acc_flat(sa_acc_flat),
    .mat_a_flat(sa_a_flat),
    .mat_b_flat(sa_b_flat),
    .mat_out_flat(sa_out_flat)
);
`else
assign sa_out_flat = 512'd0;
`endif

always @(*) begin
    sa_acc_flat = 512'd0;
    sa_a_flat = 512'd0;
    sa_b_flat = 512'd0;
    sa_mode = 2'b10;

    for (pack_idx = 0; pack_idx < 16; pack_idx = pack_idx + 1) begin
        sa_acc_flat[(pack_idx * 32) +: 32] = mrf[mat_acc_base + pack_idx];
        sa_a_flat[(pack_idx * 32) +: 32]   = mrf[mat_a_base + pack_idx];
        sa_b_flat[(pack_idx * 32) +: 32]   = mrf[mat_b_base + pack_idx];
    end

    if ((matrix_major == 5'b11110) && (Instr[26:25] == 2'b00) && (matrix_low == 2'b10))
        sa_mode = 2'b10;
    else if ((matrix_major == 5'b11100) && (Instr[26:25] == 2'b00) && (matrix_low == 2'b01))
        sa_mode = 2'b01;
    else
        sa_mode = 2'b00;
end

always @(*) begin
    MemRead = 1'b0;
    MemWrite_out = 4'b0000;
    ALUResult = 32'd0;
    WriteData_out = 32'd0;

    scalar_reg_write = 1'b0;
    scalar_rd = rd;
    scalar_wd = 32'd0;
    next_pc = PC + 32'd4;
    branch_taken = 1'b0;

    if (mat_state == MAT_LOAD) begin
        MemRead = 1'b1;
        ALUResult = mat_addr;
    end else if (mat_state == MAT_STORE) begin
        MemWrite_out = 4'b1111;
        ALUResult = mat_addr;
        WriteData_out = mrf[mat_flat_index];
    end else if (is_vector_instr) begin
        case (funct7)
            VEC_ADD8,
            VEC_ABSDIFF,
            VEC_CMPGT,
            VEC_DOT3R,
            VEC_DOT3F: begin
                scalar_reg_write = 1'b1;
                scalar_wd = vec_result;
            end
            default: begin
                scalar_reg_write = 1'b0;
            end
        endcase
    end else if (!is_matrix_instr) begin
        case (opcode)
            OPCODE_LUI: begin
                scalar_reg_write = 1'b1;
                scalar_wd = imm_u;
            end

            OPCODE_AUIPC: begin
                scalar_reg_write = 1'b1;
                scalar_wd = PC + imm_u;
            end

            OPCODE_JAL: begin
                scalar_reg_write = 1'b1;
                scalar_wd = PC + 32'd4;
                next_pc = PC + imm_j;
            end

            OPCODE_JALR: begin
                scalar_reg_write = 1'b1;
                scalar_wd = PC + 32'd4;
                next_pc = (rs1_data + imm_i) & 32'hFFFFFFFE;
            end

            OPCODE_BRANCH: begin
                case (funct3)
                    3'b000: branch_taken = (rs1_data == rs2_data);
                    3'b001: branch_taken = (rs1_data != rs2_data);
                    3'b100: branch_taken = ($signed(rs1_data) < $signed(rs2_data));
                    3'b101: branch_taken = ($signed(rs1_data) >= $signed(rs2_data));
                    3'b110: branch_taken = (rs1_data < rs2_data);
                    3'b111: branch_taken = (rs1_data >= rs2_data);
                    default: branch_taken = 1'b0;
                endcase

                if (branch_taken)
                    next_pc = PC + imm_b;
            end

            OPCODE_LOAD: begin
                if (funct3 == 3'b010) begin
                    MemRead = 1'b1;
                    ALUResult = rs1_data + imm_i;
                    scalar_reg_write = 1'b1;
                    scalar_wd = ReadData_in;
                end
            end

            OPCODE_STORE: begin
                if (funct3 == 3'b010) begin
                    MemWrite_out = 4'b1111;
                    ALUResult = rs1_data + imm_s;
                    WriteData_out = rs2_data;
                end
            end

            OPCODE_OP_IMM: begin
                scalar_reg_write = 1'b1;
                case (funct3)
                    3'b000: scalar_wd = rs1_data + imm_i;
                    3'b010: scalar_wd = ($signed(rs1_data) < $signed(imm_i)) ? 32'd1 : 32'd0;
                    3'b011: scalar_wd = (rs1_data < imm_i) ? 32'd1 : 32'd0;
                    3'b100: scalar_wd = rs1_data ^ imm_i;
                    3'b110: scalar_wd = rs1_data | imm_i;
                    3'b111: scalar_wd = rs1_data & imm_i;
                    3'b001: scalar_wd = rs1_data << Instr[24:20];
                    3'b101: begin
                        if (Instr[30])
                            scalar_wd = $signed(rs1_data) >>> Instr[24:20];
                        else
                            scalar_wd = rs1_data >> Instr[24:20];
                    end
                    default: scalar_wd = 32'd0;
                endcase
            end

            OPCODE_OP: begin
                scalar_reg_write = 1'b1;
                case (funct3)
                    3'b000: scalar_wd = funct7[5] ? (rs1_data - rs2_data) : (rs1_data + rs2_data);
                    3'b001: scalar_wd = rs1_data << rs2_data[4:0];
                    3'b010: scalar_wd = ($signed(rs1_data) < $signed(rs2_data)) ? 32'd1 : 32'd0;
                    3'b011: scalar_wd = (rs1_data < rs2_data) ? 32'd1 : 32'd0;
                    3'b100: scalar_wd = rs1_data ^ rs2_data;
                    3'b101: begin
                        if (funct7[5])
                            scalar_wd = $signed(rs1_data) >>> rs2_data[4:0];
                        else
                            scalar_wd = rs1_data >> rs2_data[4:0];
                    end
                    3'b110: scalar_wd = rs1_data | rs2_data;
                    3'b111: scalar_wd = rs1_data & rs2_data;
                    default: scalar_wd = 32'd0;
                endcase
            end

            default: begin
                scalar_reg_write = 1'b0;
            end
        endcase
    end
end

always @(posedge CLK or posedge RESET) begin
    if (RESET) begin
        PC <= PC_INIT;
        mat_state <= MAT_IDLE;
        mat_reg_id <= 3'd0;
        mat_base <= 32'd0;
        mat_stride <= 32'd0;
        mat_index <= 4'd0;

        for (e = 0; e < 32; e = e + 1)
            regs[e] <= 32'd0;

        for (e = 0; e < 128; e = e + 1)
            mrf[e] <= 32'd0;

        regs[2] <= STACK_INIT;
    end else begin
        if (mat_state == MAT_LOAD) begin
            mrf[mat_flat_index] <= ReadData_in;

            if (mat_index == 4'd15) begin
                mat_state <= MAT_IDLE;
                PC <= PC + 32'd4;
            end else begin
                mat_index <= mat_index + 4'd1;
            end
        end else if (mat_state == MAT_STORE) begin
            if (mat_index == 4'd15) begin
                mat_state <= MAT_IDLE;
                PC <= PC + 32'd4;
            end else begin
                mat_index <= mat_index + 4'd1;
            end
        end else if (is_matrix_instr) begin
            if ((matrix_major == 5'b11111) && (Instr[26:25] == 2'b00) && (matrix_low == 2'b00) && (rs1 == 5'd0) && (rs2 == 5'd0)) begin
                for (e = 0; e < 16; e = e + 1)
                    mrf[matrix_reg_base + e] <= 32'd0;
                PC <= PC + 32'd4;
            end else if ((matrix_major == 5'b00000) && (Instr[26:25] == 2'b00) && (matrix_low == 2'b10)) begin
                mat_state <= MAT_LOAD;
                mat_reg_id <= matrix_reg;
                mat_base <= rs1_data;
                mat_stride <= rs2_data;
                mat_index <= 4'd0;
            end else if ((matrix_major == 5'b00001) && (Instr[26:25] == 2'b10) && (matrix_low == 2'b10)) begin
                mat_state <= MAT_STORE;
                mat_reg_id <= matrix_reg;
                mat_base <= rs1_data;
                mat_stride <= rs2_data;
                mat_index <= 4'd0;
            end else if (((matrix_major == 5'b11110) && (Instr[26:25] == 2'b00) && (matrix_low == 2'b10)) ||
                           ((matrix_major == 5'b11100) && (Instr[26:25] == 2'b00) && (matrix_low == 2'b01)) ||
                           ((matrix_major == 5'b00010) && (Instr[26:25] == 2'b00) && (matrix_low == 2'b00))) begin
                for (e = 0; e < 16; e = e + 1)
                    mrf[mat_acc_base + e] <= sa_out_flat[(e * 32) +: 32];
                PC <= PC + 32'd4;
            end else begin
                PC <= PC + 32'd4;
            end
        end else begin
            PC <= next_pc;

            if (scalar_reg_write && (scalar_rd != 5'd0))
                regs[scalar_rd] <= scalar_wd;
        end

        regs[0] <= 32'd0;
    end
end

endmodule

module PackedValueVectorUnit(
    input [6:0] op,
    input [31:0] a,
    input [31:0] b,
    output reg [31:0] result
);

function [31:0] pack_add8;
    input [31:0] lhs;
    input [31:0] rhs;
    reg [8:0] s0;
    reg [8:0] s1;
    reg [8:0] s2;
    reg [8:0] s3;
    begin
        s0 = lhs[7:0] + rhs[7:0];
        s1 = lhs[15:8] + rhs[15:8];
        s2 = lhs[23:16] + rhs[23:16];
        s3 = lhs[31:24] + rhs[31:24];
        pack_add8 = {s3[7:0], s2[7:0], s1[7:0], s0[7:0]};
    end
endfunction

function [31:0] pack_absdiff8;
    input [31:0] lhs;
    input [31:0] rhs;
    integer idx;
    reg signed [8:0] diff;
    reg [31:0] tmp;
    begin
        tmp = 32'd0;
        for (idx = 0; idx < 4; idx = idx + 1) begin
            diff = $signed({lhs[idx*8+7], lhs[idx*8 +: 8]}) - $signed({rhs[idx*8+7], rhs[idx*8 +: 8]});
            if (diff < 0)
                diff = -diff;
            tmp[idx*8 +: 8] = diff[7:0];
        end
        pack_absdiff8 = tmp;
    end
endfunction

function [31:0] pack_cmpgt8;
    input [31:0] lhs;
    input [31:0] rhs;
    integer idx;
    reg signed [7:0] lv;
    reg signed [7:0] rv;
    reg [31:0] tmp;
    begin
        tmp = 32'd0;
        for (idx = 0; idx < 4; idx = idx + 1) begin
            lv = lhs[idx*8 +: 8];
            rv = rhs[idx*8 +: 8];
            tmp[idx*8 +: 8] = (lv > rv) ? 8'hFF : 8'h00;
        end
        pack_cmpgt8 = tmp;
    end
endfunction

function signed [31:0] dot3_forward;
    input [31:0] lhs;
    input [31:0] rhs;
    reg signed [7:0] a0;
    reg signed [7:0] a1;
    reg signed [7:0] a2;
    reg signed [7:0] b0;
    reg signed [7:0] b1;
    reg signed [7:0] b2;
    begin
        a0 = lhs[7:0];
        a1 = lhs[15:8];
        a2 = lhs[23:16];
        b0 = rhs[7:0];
        b1 = rhs[15:8];
        b2 = rhs[23:16];
        dot3_forward = (a0 * b0) + (a1 * b1) + (a2 * b2);
    end
endfunction

function signed [31:0] dot3_reverse;
    input [31:0] lhs;
    input [31:0] rhs;
    reg signed [7:0] a0;
    reg signed [7:0] a1;
    reg signed [7:0] a2;
    reg signed [7:0] b0;
    reg signed [7:0] b1;
    reg signed [7:0] b2;
    begin
        a0 = lhs[7:0];
        a1 = lhs[15:8];
        a2 = lhs[23:16];
        b0 = rhs[7:0];
        b1 = rhs[15:8];
        b2 = rhs[23:16];
        dot3_reverse = (a0 * b2) + (a1 * b1) + (a2 * b0);
    end
endfunction

always @(*) begin
    case (op)
        7'b0000000: result = pack_add8(a, b);       // V
        7'b0000001: result = pack_absdiff8(a, b);   // VR
        7'b0000010: result = pack_cmpgt8(a, b);     // VCOM
        7'b0000011: result = dot3_reverse(a, b);    // CONV3
        7'b0000100: result = dot3_forward(a, b);    // MUL3
        default:    result = 32'd0;
    endcase
end

endmodule

module SystolicArray4x4Int(
    input [1:0] mode,
    input [511:0] mat_acc_flat,
    input [511:0] mat_a_flat,
    input [511:0] mat_b_flat,
    output reg [511:0] mat_out_flat
);

integer r;
integer c;
integer k;
reg signed [31:0] acc;
reg [31:0] word_a;
reg [31:0] word_b;

function signed [31:0] dot_i32;
    input [31:0] a;
    input [31:0] b;
    reg signed [63:0] product;
    begin
        product = $signed(a) * $signed(b);
        dot_i32 = product[31:0];
    end
endfunction

function signed [31:0] dot_i16;
    input [31:0] a;
    input [31:0] b;
    reg signed [15:0] a0;
    reg signed [15:0] a1;
    reg signed [15:0] b0;
    reg signed [15:0] b1;
    begin
        a0 = a[15:0];
        a1 = a[31:16];
        b0 = b[15:0];
        b1 = b[31:16];
        dot_i16 = (a0 * b0) + (a1 * b1);
    end
endfunction

function signed [31:0] dot_i8;
    input [31:0] a;
    input [31:0] b;
    reg signed [7:0] a0;
    reg signed [7:0] a1;
    reg signed [7:0] a2;
    reg signed [7:0] a3;
    reg signed [7:0] b0;
    reg signed [7:0] b1;
    reg signed [7:0] b2;
    reg signed [7:0] b3;
    begin
        a0 = a[7:0];
        a1 = a[15:8];
        a2 = a[23:16];
        a3 = a[31:24];
        b0 = b[7:0];
        b1 = b[15:8];
        b2 = b[23:16];
        b3 = b[31:24];
        dot_i8 = (a0 * b0) + (a1 * b1) + (a2 * b2) + (a3 * b3);
    end
endfunction

always @(*) begin
    mat_out_flat = 512'd0;

    for (r = 0; r < 4; r = r + 1) begin
        for (c = 0; c < 4; c = c + 1) begin
            acc = mat_acc_flat[((r * 4 + c) * 32) +: 32];

            for (k = 0; k < 4; k = k + 1) begin
                word_a = mat_a_flat[((r * 4 + k) * 32) +: 32];
                word_b = mat_b_flat[((c * 4 + k) * 32) +: 32];

                case (mode)
                    2'b10: acc = acc + dot_i32(word_a, word_b);
                    2'b01: acc = acc + dot_i16(word_a, word_b);
                    default: acc = acc + dot_i8(word_a, word_b);
                endcase
            end

            mat_out_flat[((r * 4 + c) * 32) +: 32] = acc;
        end
    end
end

endmodule

