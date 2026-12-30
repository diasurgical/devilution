/**
 * @file padpre.h
 *
 * Unused prototypes ahead of every header, PAD_PRE of them (1.00: MakefileVC passes it to the files that
 * need it). They stand in for the names of the headers those files included before ours: VC4.2 keys
 * every name in declaration order, so the code of a file depends on what came before its own. Written
 * out because the PAD_NAMES macros come later, and macros are names too.
 */
#if PAD_PRE & 1
int zzpre_1_0(int);
#endif
#if PAD_PRE & 2
int zzpre_2_0(int); int zzpre_2_1(int);
#endif
#if PAD_PRE & 4
int zzpre_4_0(int); int zzpre_4_1(int); int zzpre_4_2(int); int zzpre_4_3(int);
#endif
#if PAD_PRE & 8
int zzpre_8_0(int); int zzpre_8_1(int); int zzpre_8_2(int); int zzpre_8_3(int);
int zzpre_8_4(int); int zzpre_8_5(int); int zzpre_8_6(int); int zzpre_8_7(int);
#endif
#if PAD_PRE & 16
int zzpre_16_0(int); int zzpre_16_1(int); int zzpre_16_2(int); int zzpre_16_3(int);
int zzpre_16_4(int); int zzpre_16_5(int); int zzpre_16_6(int); int zzpre_16_7(int);
int zzpre_16_8(int); int zzpre_16_9(int); int zzpre_16_10(int); int zzpre_16_11(int);
int zzpre_16_12(int); int zzpre_16_13(int); int zzpre_16_14(int); int zzpre_16_15(int);
#endif
#if PAD_PRE & 32
int zzpre_32_0(int); int zzpre_32_1(int); int zzpre_32_2(int); int zzpre_32_3(int);
int zzpre_32_4(int); int zzpre_32_5(int); int zzpre_32_6(int); int zzpre_32_7(int);
int zzpre_32_8(int); int zzpre_32_9(int); int zzpre_32_10(int); int zzpre_32_11(int);
int zzpre_32_12(int); int zzpre_32_13(int); int zzpre_32_14(int); int zzpre_32_15(int);
int zzpre_32_16(int); int zzpre_32_17(int); int zzpre_32_18(int); int zzpre_32_19(int);
int zzpre_32_20(int); int zzpre_32_21(int); int zzpre_32_22(int); int zzpre_32_23(int);
int zzpre_32_24(int); int zzpre_32_25(int); int zzpre_32_26(int); int zzpre_32_27(int);
int zzpre_32_28(int); int zzpre_32_29(int); int zzpre_32_30(int); int zzpre_32_31(int);
#endif
#if PAD_PRE & 64
int zzpre_64_0(int); int zzpre_64_1(int); int zzpre_64_2(int); int zzpre_64_3(int);
int zzpre_64_4(int); int zzpre_64_5(int); int zzpre_64_6(int); int zzpre_64_7(int);
int zzpre_64_8(int); int zzpre_64_9(int); int zzpre_64_10(int); int zzpre_64_11(int);
int zzpre_64_12(int); int zzpre_64_13(int); int zzpre_64_14(int); int zzpre_64_15(int);
int zzpre_64_16(int); int zzpre_64_17(int); int zzpre_64_18(int); int zzpre_64_19(int);
int zzpre_64_20(int); int zzpre_64_21(int); int zzpre_64_22(int); int zzpre_64_23(int);
int zzpre_64_24(int); int zzpre_64_25(int); int zzpre_64_26(int); int zzpre_64_27(int);
int zzpre_64_28(int); int zzpre_64_29(int); int zzpre_64_30(int); int zzpre_64_31(int);
int zzpre_64_32(int); int zzpre_64_33(int); int zzpre_64_34(int); int zzpre_64_35(int);
int zzpre_64_36(int); int zzpre_64_37(int); int zzpre_64_38(int); int zzpre_64_39(int);
int zzpre_64_40(int); int zzpre_64_41(int); int zzpre_64_42(int); int zzpre_64_43(int);
int zzpre_64_44(int); int zzpre_64_45(int); int zzpre_64_46(int); int zzpre_64_47(int);
int zzpre_64_48(int); int zzpre_64_49(int); int zzpre_64_50(int); int zzpre_64_51(int);
int zzpre_64_52(int); int zzpre_64_53(int); int zzpre_64_54(int); int zzpre_64_55(int);
int zzpre_64_56(int); int zzpre_64_57(int); int zzpre_64_58(int); int zzpre_64_59(int);
int zzpre_64_60(int); int zzpre_64_61(int); int zzpre_64_62(int); int zzpre_64_63(int);
#endif
#if PAD_PRE & 128
int zzpre_128_0(int); int zzpre_128_1(int); int zzpre_128_2(int); int zzpre_128_3(int);
int zzpre_128_4(int); int zzpre_128_5(int); int zzpre_128_6(int); int zzpre_128_7(int);
int zzpre_128_8(int); int zzpre_128_9(int); int zzpre_128_10(int); int zzpre_128_11(int);
int zzpre_128_12(int); int zzpre_128_13(int); int zzpre_128_14(int); int zzpre_128_15(int);
int zzpre_128_16(int); int zzpre_128_17(int); int zzpre_128_18(int); int zzpre_128_19(int);
int zzpre_128_20(int); int zzpre_128_21(int); int zzpre_128_22(int); int zzpre_128_23(int);
int zzpre_128_24(int); int zzpre_128_25(int); int zzpre_128_26(int); int zzpre_128_27(int);
int zzpre_128_28(int); int zzpre_128_29(int); int zzpre_128_30(int); int zzpre_128_31(int);
int zzpre_128_32(int); int zzpre_128_33(int); int zzpre_128_34(int); int zzpre_128_35(int);
int zzpre_128_36(int); int zzpre_128_37(int); int zzpre_128_38(int); int zzpre_128_39(int);
int zzpre_128_40(int); int zzpre_128_41(int); int zzpre_128_42(int); int zzpre_128_43(int);
int zzpre_128_44(int); int zzpre_128_45(int); int zzpre_128_46(int); int zzpre_128_47(int);
int zzpre_128_48(int); int zzpre_128_49(int); int zzpre_128_50(int); int zzpre_128_51(int);
int zzpre_128_52(int); int zzpre_128_53(int); int zzpre_128_54(int); int zzpre_128_55(int);
int zzpre_128_56(int); int zzpre_128_57(int); int zzpre_128_58(int); int zzpre_128_59(int);
int zzpre_128_60(int); int zzpre_128_61(int); int zzpre_128_62(int); int zzpre_128_63(int);
int zzpre_128_64(int); int zzpre_128_65(int); int zzpre_128_66(int); int zzpre_128_67(int);
int zzpre_128_68(int); int zzpre_128_69(int); int zzpre_128_70(int); int zzpre_128_71(int);
int zzpre_128_72(int); int zzpre_128_73(int); int zzpre_128_74(int); int zzpre_128_75(int);
int zzpre_128_76(int); int zzpre_128_77(int); int zzpre_128_78(int); int zzpre_128_79(int);
int zzpre_128_80(int); int zzpre_128_81(int); int zzpre_128_82(int); int zzpre_128_83(int);
int zzpre_128_84(int); int zzpre_128_85(int); int zzpre_128_86(int); int zzpre_128_87(int);
int zzpre_128_88(int); int zzpre_128_89(int); int zzpre_128_90(int); int zzpre_128_91(int);
int zzpre_128_92(int); int zzpre_128_93(int); int zzpre_128_94(int); int zzpre_128_95(int);
int zzpre_128_96(int); int zzpre_128_97(int); int zzpre_128_98(int); int zzpre_128_99(int);
int zzpre_128_100(int); int zzpre_128_101(int); int zzpre_128_102(int); int zzpre_128_103(int);
int zzpre_128_104(int); int zzpre_128_105(int); int zzpre_128_106(int); int zzpre_128_107(int);
int zzpre_128_108(int); int zzpre_128_109(int); int zzpre_128_110(int); int zzpre_128_111(int);
int zzpre_128_112(int); int zzpre_128_113(int); int zzpre_128_114(int); int zzpre_128_115(int);
int zzpre_128_116(int); int zzpre_128_117(int); int zzpre_128_118(int); int zzpre_128_119(int);
int zzpre_128_120(int); int zzpre_128_121(int); int zzpre_128_122(int); int zzpre_128_123(int);
int zzpre_128_124(int); int zzpre_128_125(int); int zzpre_128_126(int); int zzpre_128_127(int);
#endif
#if PAD_PRE & 256
int zzpre_256_0(int); int zzpre_256_1(int); int zzpre_256_2(int); int zzpre_256_3(int);
int zzpre_256_4(int); int zzpre_256_5(int); int zzpre_256_6(int); int zzpre_256_7(int);
int zzpre_256_8(int); int zzpre_256_9(int); int zzpre_256_10(int); int zzpre_256_11(int);
int zzpre_256_12(int); int zzpre_256_13(int); int zzpre_256_14(int); int zzpre_256_15(int);
int zzpre_256_16(int); int zzpre_256_17(int); int zzpre_256_18(int); int zzpre_256_19(int);
int zzpre_256_20(int); int zzpre_256_21(int); int zzpre_256_22(int); int zzpre_256_23(int);
int zzpre_256_24(int); int zzpre_256_25(int); int zzpre_256_26(int); int zzpre_256_27(int);
int zzpre_256_28(int); int zzpre_256_29(int); int zzpre_256_30(int); int zzpre_256_31(int);
int zzpre_256_32(int); int zzpre_256_33(int); int zzpre_256_34(int); int zzpre_256_35(int);
int zzpre_256_36(int); int zzpre_256_37(int); int zzpre_256_38(int); int zzpre_256_39(int);
int zzpre_256_40(int); int zzpre_256_41(int); int zzpre_256_42(int); int zzpre_256_43(int);
int zzpre_256_44(int); int zzpre_256_45(int); int zzpre_256_46(int); int zzpre_256_47(int);
int zzpre_256_48(int); int zzpre_256_49(int); int zzpre_256_50(int); int zzpre_256_51(int);
int zzpre_256_52(int); int zzpre_256_53(int); int zzpre_256_54(int); int zzpre_256_55(int);
int zzpre_256_56(int); int zzpre_256_57(int); int zzpre_256_58(int); int zzpre_256_59(int);
int zzpre_256_60(int); int zzpre_256_61(int); int zzpre_256_62(int); int zzpre_256_63(int);
int zzpre_256_64(int); int zzpre_256_65(int); int zzpre_256_66(int); int zzpre_256_67(int);
int zzpre_256_68(int); int zzpre_256_69(int); int zzpre_256_70(int); int zzpre_256_71(int);
int zzpre_256_72(int); int zzpre_256_73(int); int zzpre_256_74(int); int zzpre_256_75(int);
int zzpre_256_76(int); int zzpre_256_77(int); int zzpre_256_78(int); int zzpre_256_79(int);
int zzpre_256_80(int); int zzpre_256_81(int); int zzpre_256_82(int); int zzpre_256_83(int);
int zzpre_256_84(int); int zzpre_256_85(int); int zzpre_256_86(int); int zzpre_256_87(int);
int zzpre_256_88(int); int zzpre_256_89(int); int zzpre_256_90(int); int zzpre_256_91(int);
int zzpre_256_92(int); int zzpre_256_93(int); int zzpre_256_94(int); int zzpre_256_95(int);
int zzpre_256_96(int); int zzpre_256_97(int); int zzpre_256_98(int); int zzpre_256_99(int);
int zzpre_256_100(int); int zzpre_256_101(int); int zzpre_256_102(int); int zzpre_256_103(int);
int zzpre_256_104(int); int zzpre_256_105(int); int zzpre_256_106(int); int zzpre_256_107(int);
int zzpre_256_108(int); int zzpre_256_109(int); int zzpre_256_110(int); int zzpre_256_111(int);
int zzpre_256_112(int); int zzpre_256_113(int); int zzpre_256_114(int); int zzpre_256_115(int);
int zzpre_256_116(int); int zzpre_256_117(int); int zzpre_256_118(int); int zzpre_256_119(int);
int zzpre_256_120(int); int zzpre_256_121(int); int zzpre_256_122(int); int zzpre_256_123(int);
int zzpre_256_124(int); int zzpre_256_125(int); int zzpre_256_126(int); int zzpre_256_127(int);
int zzpre_256_128(int); int zzpre_256_129(int); int zzpre_256_130(int); int zzpre_256_131(int);
int zzpre_256_132(int); int zzpre_256_133(int); int zzpre_256_134(int); int zzpre_256_135(int);
int zzpre_256_136(int); int zzpre_256_137(int); int zzpre_256_138(int); int zzpre_256_139(int);
int zzpre_256_140(int); int zzpre_256_141(int); int zzpre_256_142(int); int zzpre_256_143(int);
int zzpre_256_144(int); int zzpre_256_145(int); int zzpre_256_146(int); int zzpre_256_147(int);
int zzpre_256_148(int); int zzpre_256_149(int); int zzpre_256_150(int); int zzpre_256_151(int);
int zzpre_256_152(int); int zzpre_256_153(int); int zzpre_256_154(int); int zzpre_256_155(int);
int zzpre_256_156(int); int zzpre_256_157(int); int zzpre_256_158(int); int zzpre_256_159(int);
int zzpre_256_160(int); int zzpre_256_161(int); int zzpre_256_162(int); int zzpre_256_163(int);
int zzpre_256_164(int); int zzpre_256_165(int); int zzpre_256_166(int); int zzpre_256_167(int);
int zzpre_256_168(int); int zzpre_256_169(int); int zzpre_256_170(int); int zzpre_256_171(int);
int zzpre_256_172(int); int zzpre_256_173(int); int zzpre_256_174(int); int zzpre_256_175(int);
int zzpre_256_176(int); int zzpre_256_177(int); int zzpre_256_178(int); int zzpre_256_179(int);
int zzpre_256_180(int); int zzpre_256_181(int); int zzpre_256_182(int); int zzpre_256_183(int);
int zzpre_256_184(int); int zzpre_256_185(int); int zzpre_256_186(int); int zzpre_256_187(int);
int zzpre_256_188(int); int zzpre_256_189(int); int zzpre_256_190(int); int zzpre_256_191(int);
int zzpre_256_192(int); int zzpre_256_193(int); int zzpre_256_194(int); int zzpre_256_195(int);
int zzpre_256_196(int); int zzpre_256_197(int); int zzpre_256_198(int); int zzpre_256_199(int);
int zzpre_256_200(int); int zzpre_256_201(int); int zzpre_256_202(int); int zzpre_256_203(int);
int zzpre_256_204(int); int zzpre_256_205(int); int zzpre_256_206(int); int zzpre_256_207(int);
int zzpre_256_208(int); int zzpre_256_209(int); int zzpre_256_210(int); int zzpre_256_211(int);
int zzpre_256_212(int); int zzpre_256_213(int); int zzpre_256_214(int); int zzpre_256_215(int);
int zzpre_256_216(int); int zzpre_256_217(int); int zzpre_256_218(int); int zzpre_256_219(int);
int zzpre_256_220(int); int zzpre_256_221(int); int zzpre_256_222(int); int zzpre_256_223(int);
int zzpre_256_224(int); int zzpre_256_225(int); int zzpre_256_226(int); int zzpre_256_227(int);
int zzpre_256_228(int); int zzpre_256_229(int); int zzpre_256_230(int); int zzpre_256_231(int);
int zzpre_256_232(int); int zzpre_256_233(int); int zzpre_256_234(int); int zzpre_256_235(int);
int zzpre_256_236(int); int zzpre_256_237(int); int zzpre_256_238(int); int zzpre_256_239(int);
int zzpre_256_240(int); int zzpre_256_241(int); int zzpre_256_242(int); int zzpre_256_243(int);
int zzpre_256_244(int); int zzpre_256_245(int); int zzpre_256_246(int); int zzpre_256_247(int);
int zzpre_256_248(int); int zzpre_256_249(int); int zzpre_256_250(int); int zzpre_256_251(int);
int zzpre_256_252(int); int zzpre_256_253(int); int zzpre_256_254(int); int zzpre_256_255(int);
#endif
