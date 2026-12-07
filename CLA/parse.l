%option noyywrap
%option yylineno
%{
class Node;
#include "stdlib.h"
#include <string>
#include <map>
#include <list>
#include <vector>
#include <iostream>
#include "myParticle.h"
#include "b.hpp"
// Removed from the rules section after the NB rule, kept here for reference (flex rejects comments there).
// It never matched: [-]?{real} -> NB comes first and takes the same text.
// {real} sscanf(yytext, "%lf",&yylval.real);return PNB ;

// Position of the current token, used in error messages (see cl_report in parse.y)
int cl_tokcol = 1;   // column where the current token starts
int cl_toklen = 0;   // length of the current token
static int cl_col = 1; // column of the next character
#define YY_USER_ACTION { cl_tokcol = cl_col; cl_toklen = yyleng; \
                         for (int i = 0; i < yyleng; i++) { if (yytext[i] == '\n') cl_col = 1; else cl_col++; } }
void cl_bad_char(const char *txt);          // reports a character no rule accepts
void cl_lexer_fatal(const char *msg);       // reports the position and exits (no C++ attributes here: flex passes this block through m4)
#define YY_FATAL_ERROR(msg) cl_lexer_fatal(msg)
%}
digit   [0-9]
integer {digit}+
exp     [eE][+-]?{integer}
real    {integer}(\.{integer})?({exp})?
varname [a-zA-Z]+{integer}
vardef {varname}" "?":"" "?.*"\n"
%%
[dD][eE][fF]|[dD][eE][fF][iI][Nn][eE] return DEF;//case sensitive in this case
[cC][mM][dD]|[cC][uU][tT]|[sS][eE][lL][eE][cC][tT] return CMD;
[rR][eE][jJ][eE][cC][tT] return REJEC;
[oO][bB][jJ]|[oO][bB][jJ][eE][cC][tT] return OBJ;
[aA][lL][gG][oO]|[rR][eE][gG][iI][oO][nN]|"algorithm" return ALGO;
"TRGe" return TRGE;
"TRGm" return TRGM;

[iI][nN][fF][oO] return ADLINFO;
"experiment" return PAPEXPERIMENT;
"id" return PAPID;
[tT][iI][tT][lL][eE] return PAPTITLE;
"publication" return PAPPUBLICATION;
"sqrtS" return PAPSQRTS;
"lumi"  return PAPLUMI;
"arXiv" return PAPARXIV;
"hepdata" return PAPHEPDATA;
"doi"    return PAPDOI;

"counts"  return COUNTS;
"countsformat" return COUNTSFORMAT;
"stat" return ERR_STAT;
"syst" return ERR_SYST;
"process" return PROCESS;

"systematic" return SYSTEMATIC;
"ttree" return SYST_TTREE;
"weight_mc"    return SYST_W_MC;
"weight_pileup"    return SYST_W_PILEUP;
"weight_jvt"    return SYST_W_JVT;
"weight_leptonSF" return SYST_W_LEP;
"weight_BTagSF"   return SYST_W_BTAG;
"RunYear" return RUNYEAR;
"mcChannelNumber" return MCCHANNELNUMBER;
[eE][vV][eE][nN][tT][nN][oO] return EVENTNO;
[rR][uU][nN][nN][oO] return RUNNO;
[lL][bB][nN][oO] return LBNO;
"OME" return OME;
"BDT" return BDT;

[pP][rR][iI][nN][tT] return PRINT;
[oO][nN]|[tT][rR][uU][eE] return TRUE; 
[oO][fF][fF]|[fF][aA][lL][sS][eE] return FALSE; 
[Nn][Vv][Aa][Rr][Ss] return NVARS;
[eE][rR][rR][oO][rR][sS] return ERRORS;
[tT][aA][bB][lL][eE][tT][yY][pP][eE] return TABLETYPE;
[tT][aA][kK][eE]|[uU][sS][iI][nN][gG] return TAKE;
[hH][iI][sS][tT][oO] return HISTO;
[wW][eE][iI][gG][hH][tT] return WEIGHT;
[tT][aA][bB][lL][eE] return TABLE;
[Ss][Kk][Ii][Pp][Hh][Ii][Ss][Tt][Oo][Ss] return SKPH;
[Ss][Kk][Ii][Pp][Ee][Ff][Ff][Ss] return SKPE;
[Gg][Ee][Nn] return GEN;
[eE][lL][eE]|"Electron"|"electron" return ELE;//particles
[mM][uU][oO]|"Muon"|"muon" return MUO;
[tT][aA][uU] return TAU;
[tT][rR][kK] return TRK;
[pP][hH][oO]|"Photon" return PHO;
[jJ][eE][tT] return JET;
[fF][jJ][eE][tT]|"FatJet" return FJET;
[qQ][gG][jJ][eE][tT] return QGJET;
[bB][iI][nN] return BINS;
"daughters"|"constituents" return CONSTITS;
"NUMET" return NUMET;
"METLV" return METLV;
"LEP" return LEP;
[hH][lL][tT] return HLT;
"BJET" return BJET;
[iI][nN][dD][eE][xX] return IDX;

[Mm][eE][tT][sS][iI][gG] return METSIGNIF;
"hardMET" return HARDMET;
"hardMETphi" return HARDMETPHI;
"applyHM" return APPLYHM;
"applyPTF"|"scalePT"  return APPLYPTF;
"applyEF"|"scaleE"  return APPLYEF;
"genPartIdx" return GENPARTIDX;

[uU][nN][iI][oO][nN] return UNION;
[aA][lL][iI][aA][sS] return ALIAS;

[bB][tT][aA][gG] return ISBTAG;
[cC][tT][aA][gG] return ISCTAG;
[tT][aA][uU][tT][aA][gG] return ISTAUTAG;

[pP][dD][gG][iI][dD] return PDGID;
[fF][lL][aA][vV][oO][rR]|[bB][tT][aA][gG][gG][eE][rR] return FLAVOR;
[tT][aA][uU]32 return TAU32;
[pP][tT][cC][oO][nN][eE] return PTCONE;
[eE][tT][cC][oO][nN][eE] return ETCONE;

[vV][eE][rR][tT][eE][xX][tT] return VERT;
[vV][eE][rR][tT][eE][xX][xX] return VERX;
[vV][eE][rR][tT][eE][xX][yY] return VERY;
[vV][eE][rR][tT][eE][xX][zZ] return VERZ;
[vV][eE][rR][tT][eE][xX][tT][rR] return VERTR;
daughterX return DAUGHTERX;
daughterY return DAUGHTERY;

[iI][sS][tT][iI][gG][hH][tT] return ISTIGHT;
[mM][eE][dD][iI][uU][mM] return ISMEDIUM;
[lL][oO][oO][sS][eE] return ISLOOSE;
"fmegajets" return FMEGAJETS;
"fhemisphere" return FHEMISPHERE;
"fMR" return FMR;
"fMTR" return FMTR;
"fMT2" return FMT2;
"fMTauTau" return FMTAUTAU;
[mM][iI][nN][iI][iI][sS][oO] return MINIISO;
[aA][bB][sS][iI][sS][oO] return ABSISO;

"dxy"|[dD]"0" return DXY;
"edxy"|[eE][dD]"0" return EDXY;
"dz" return DZ;
"edz" return EDZ;
"Z0" return Z0;

"m_HF_Classification" return HFCLASSIFICATION; // generalize event variables.
"fTTrr" return TTBARNNLOREC;

[pP][hH][iI] return PHI;//functions
[eE][tT][aA] return ETA;
[rR][aA][pP] return RAP;
[Aa][bB][sS][Ee][tT][aA] return ABSETA;
[tT][hH][eE][tT][aA] return THETA;
[pP][tT] return PT;
[pP][zZ] return PZ;
[dD][rR] return DR;
[dD][pP][hH][iI] return DPHI;
[dD][eE][tT][aA] return DETA;
[cC][rR][oO][sS][sS] return CROSS;
[dD][oO][tT] return DOTP;
[sS][iI][zZ][eE]|"Count"|"NumOf" return NUMOF;//no arg funcs 
[nN][bB][jJ] return NBF;
[fF][hH][tT] return HT; // attention
[nN][hH][iI][gG][gG][sS][rR][eE][cC] return NHIGGSREC; // ATLAS EXOT-2021-31 nHiggs
[nN][wW][zZ][hH][aA][dD] return NWZHAD;                // ATLAS EXOT-2021-31 nWZhad
"MET" return MET;
"fAplanarity" return APLANARITY;
"fSphericity" return SPHERICITY;
"LEPsf" return LEPSF;
"bTagSF" return BTAGSF;
"XSLumiCorrSF" return XSLUMICORRSF;

[aA][nN][yY][oO][fF] return ANYOF;
[aA][lL][lL][oO][fF] return ALLOF;
[aA][lL][lL] return ALL;
[nN][oO][nN][eE] return NONE;
"=="|"EQ" return EQ;//comparison operators
"!="|"NE" return NE;
"~!" return MAXIMIZE;
"~=" return MINIMIZE;
"<="|"LE" return LE;
">="|"GE" return GE;
"<"|"LT" return LT;
">"|"GT" return GT;
"[]" return IRG;
"][" return ERG;
"AND"|"&&"|"and" return AND;//logical ops
"OR"|"||"|"or" return OR;
"NOT" return NOT;
^"#@line "[0-9]+[^\n]*\n yylineno = atoi(yytext+7); // the next line is line N of the ADL file of the user (marker written by the CLA drivers; no apostrophes in flex actions)
"#"[^\n]* ;
[ \t\r\n] ; // \r: files with Windows line endings
[aA][vV][eE] return AVE;
[sS][uU][mM] return SUM;
[aA][dD][dD] return ADD;
[sS][aA][vV][eE] return SAVE;
[cC][sS][vV] return CSV;
[Aa][Ss][Cc][Ee][Nn][Dd] return ASCEND;
[Dd][Ee][Ss][Cc][Ee][Nn][Dd] return DESCEND;
[tT][aA][nN] return TAN;
[sS][iI][nN] return SIN;
[cC][oO][sS] return COS;
[sS][iI][nN][hH] return SINH;
[cC][oO][sS][hH] return COSH;
[tT][aA][nN][hH] return TANH;
[eE][xX][pP] return EXP;
[lL][oO][gG] return LOG;
[Hh][Ss][Tt][Ee][Pp] return HSTEP;
[dD][Ee][lL][Tt][aA] return DELTA;
[aA][bB][sS] return ABS;
[sS][qQ][rR][tT] return SQRT;
[sS][oO][rR][tT] return SORT;
[cC][oO][mM][bB] return COMB;
[pP][eE][rR][mM] return PERM;
[mM][iI][nN] return MIN;
[mM][aA][xX] return MAX;
"+-"|"-+" return PM;
">>" return BWR;
"<<" return BWL;
[-]?{integer} sscanf(yytext, "%d",&yylval.integer);return INT;
[-]?{real} sscanf(yytext, "%lf",&yylval.real);return NB ;
[-+*/()&|^:\[\]{}_mqPE,?=] return *yytext;
[a-zA-Z0-9]+(?:_[a-zA-Z]+[a-zA-Z0-9]*)*[a-zA-Z0-9]+ yylval.s=strdup(yytext);return ID;
"\""[^\"]*"\"" yylval.s=strdup(yytext);return HID;
[\xC2-\xF4][\x80-\xBF]+ cl_bad_char(yytext); return LEXERROR;
. cl_bad_char(yytext); return LEXERROR;
%%
// Start reading a new card file: line and column counting restart at 1
void cl_lexer_start(FILE *f) {
  yyrestart(f);
  yylineno = 1;
  cl_col = 1;
}
