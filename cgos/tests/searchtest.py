#!/usr/bin/env python3
"""G3a: search finds AQA Paper 3's words (AQA 7357/3 Jun23 Q10, Q11, and the routes to Q14(b)-Q17).
    tests/searchtest.py [-v]                  COST_SIM=path: another build
Keys from HOME as the zero-knowledge student types them: HOME, OK (Calculate), SHIFT CATALOG, the word's letters
(no ALPHA; ten are kept). The words drawn are read from SIM_TEXTLOG (no frames, so no real-OS image needed):
1. each exam word's row comes first (or is listed, or comes above a typed command), drawn in full;
2. EXE on it: the fact (Q10 pmcc, now with what r looks like for Jun25 Q13; Q11 mutually exclusive, conditional) or
   where the screen is;
3. each route a row names, replayed from HOME: the screen is there;
4. rows that were there keep their place (STATI, COMPOS, TANGENT, BINOMIAL); + off: no search;
5. Q10's and Q11's answers worked out here (fractions, a small sample space) and found in what the screen says (Q10:
   the bounds read from "r is -1 to 1 only");
6. Jun22 Q18(c), Jun24 Q14 (sums given, no data): the row's lines with the questions' numbers put in give the mark
   schemes' 1.73 and sqrt(2.81/40) = 0.265, and 2700 and 400 (sigma, divide by n: Jun24 takes 400 only), also typed in
   Calculate from HOME (the novice's keys: MEAN, the row); on random data they agree with python's statistics module
   (pstdev); STANDARD and DEVIATION list the row third, MEAN second (MEAN DOWN EXE), UNBIASED doesn't (unbiased is Sxx /
   (n-1), which the row doesn't say);
7. Jun22 Q16(c), Q18(b)(iii) (independent, both): INDEPENDE lists the row first and binterm() (Paper 1) second, BOTH
   finds it; its lines with the questions' numbers put in give 0.112 and 153/1280 not= 21/240 (not independent), and
   they agree with counting two picks and with the conditional test;
8. Jun22 Q18(d) (compare, no data lists): COMPARE, SPREAD, VARIED (and AVERAGE, meanval() second) list the row first;
   its rule (the data's statistic, mean or SD, before the slash) with Summer's 1.78, 0.23 and (c)'s 1.73, 0.268 (or 0.265)
   picks the groups the mark scheme does, and the sentences have its words and none it refuses;
9. Jun22 Q11 (X ~ N(14, 0.35), circle the standard deviation): STANDARD, the Normal row (found by its text), EXE, from
   Calculate and from HOME; STANDARD and DEVIATION list it second (1-Variable first, the sums row third), so the keys
   as played, HOME CATALOG STANDARD DOWN EXE, open it and not the sums row: the row lines N(mu, sigma^2) up with the
   question, so 0.35 is the variance, and its root(2nd) typed in Calculate gives 0.5916 -> 0.59 (the mark scheme's
   circle; python's sqrt).
10. Jun22 Q12 (box plot 1, 4, 6, 17, 23; circle the shape): SKEWED, SYMMETRICA, BOX (and the novice's other words) list
   the box plot row first, SKEW keeps vmeet() (Paper 1) second; EXE, also from HOME; the plot's five numbers put on the
   label's five names and through its rule give 11 > 2, positive skew (the mark scheme's circle), a symmetric and a
   negatively skewed plot give the other two, and the rule agrees with the exponential, its mirror and the Normal.
11. Jun22 Q15(a) (every 100th adult on a town's electoral register; identify the population): POPULATION, CENSUS, FRAME
   list the population row first; EXE, also from HOME; the question's sample put into its line gives "all adults on the
   electoral register" (the mark scheme's B1 needs the register: "adults in the town" is B0).
12. Jun22 Q16(b)(i), (c) (240 households, a table of counts; cat only; cat and tortoise independent?): PROBABILIT, CHOSEN,
   TOTAL (and RANDOM, TABLE, COUNTS) list the counts row first, dtable() still listed; EXE, also from HOME; the table put
   into its two lines and then into the Independent events row gives 153/1280 not= 7/80 (not independent) and 101/240,
   as the mark scheme, and the same numbers come from counting 240 households built from the mark scheme's Venn regions;
   the line's "all of A" is the table's C (153) and, on the Venn, C's four regions added (not the 239 of every C column).
13. Jun23 Q13 (20% bronze, 80% silver, two coins, the first placed back; (a) same type, (b) both bronze given at least one):
   ATLEAST, SAME, TYPE list the row first, LEAST keeps leastn() first and lists it second, ONE and ON don't list it (they
   stay Paper 1/2's "one-to-one" route to inverse(), so the label says "1"); REPLACE, REPLACED, REPLACEMEN, PUTBACK list it
   first, BACK lists it; P, PUT, NO, BOTH, PLACES don't; EXE, also from HOME. Its label and lines with the question's
   numbers ("places it back": the put-back line, P(both A) = P(A) x P(A)) give 0.04 + 0.64 = 0.68 and 1 - 0.64 = 0.36, the
   Conditional row then 0.04/0.36 = 1/9, as the mark scheme, also typed in Calculate from HOME; the Independent events row
   (BOTH) agrees; the label and lines agree with counting picks, and the put-back line fails for picks not put back.
14. Jun24 Q13 ((A u C) n B: which Venn diagram) and Q18(a)(ii), (iii) (a table of probabilities; P[(G n H)'], P(H | G')):
   VENN, UNION, COMPLEMENT, SYMBOLS list the symbols row first, PROBABILIT second (the counts row still first), EVENT
   second (Independent events first); INTERSECTI, NOT, NOTATION, SET (vmeet(), fnrange(): Paper 1/2) and REGION
   (binomtest()) list what they did and never the row, EVEN keeps nproof() second, COMPLETE compsq() and UNIT vmag() first;
   EXE, also from HOME; it draws Casio's cap and cup (E6 C4, E6 C3); the
   questions' symbols turned into the screen's words pick the third diagram (the four written as their shaded regions)
   and give 1 - 0.21 = 0.79 and, with the Conditional row, 0.07/0.61 = 7/61, as the mark scheme and as counting 100.
15. Jun24 Q12 (a frequency table of websites visited by 84 students; circle the IQR: 3, 4, 19, 42): FREQUENCY,
   FREQUENCIES, FREQ list the frequency row first, INTERQUART, IQR, QUARTILE second (1-Variable, "data in List 1", still
   first); F keeps factor() (Paper 1) first, INTER, MEAN, TABLE don't have it on their page; EXE, also from HOME (INTERQUART,
   DOWN to the row by its text); + off: no row. Q12 replayed from HOME as the lines say (values in List 1, frequencies in
   List 2, the Setup row and choice they name found by their text, Results tab: TOOLS > Comment): n=84 and IQR=3, Results
   Q1=2, Q3=5, as python gets from the 84 values with 1-Variable's rule (the halves' medians; statistics.quantiles agrees);
   the same keys without the Setup step give 4, the paper's wrong second choice.
16. Jun24 Q18 (a table of probabilities: G and H 0.21, G and H' 0.18, G' and H 0.07, G' and H' 0.54): PROBABILIT and
   TABLE list the "1 = P(A) + P(A')" row third (the counts and Venn rows keep first and second, the counts row and dtable()
   keep first and second), leastn() goes to PROBABILIT's second page; P, PR, PRO, TA (Paper 1/2 commands) don't list it;
   EXE, also from HOME; + off: no row. Q18 worked through the rows' lines, the table's total read from this row: (a)(i)
   (0.21 + 0.18) / 1 = 0.39, (a)(ii) 1 - 0.21 = 0.79, (a)(iii) 0.07 / (1 - 0.39) = 7/61, (b) 0.39 x 0.28 = 0.1092 not=
   0.21, not independent, as the mark scheme, python on the four cells and counting 100 employees.
17. Jun25 Q16 (a histogram of 340 people's distances to work, frequency density with no scale): HISTOGRAM lists the two
   histogram rows first and second; WIDTH, GROUPED, NUMBER list one first, DENSITY second (cpdf() keeps first), FREQUENCY
   second (#62's row keeps first), SKEW third (the box plot row and vmeet() keep first and second); CLASS doesn't (CLA keeps
   Maclaurin Expansions third), AREA and ESTIMATE never list them; H, DEN, FR, W, SK keep their Paper 1/2 commands (the
   rows are SC_SAY, listed after commands); EXE and DOWN EXE, also from HOME; + off: no row. Q16 worked through the rows'
   lines with the bars read from the paper: (a)(i) the bar squares counted (no scale on the axis), 340 x 19 / 34 = 190 in
   big squares (340 x 475 / 850 in small ones; the mark scheme's 340 / 17 x 9.5 in units agrees), (a)(ii) the exact
   distances are unknown, (b) the long tail is on the left: negative, (c) the class widths differ, as the mark scheme and
   python on the bars (frequencies, mean below the median).
18. Jun25 Q17(b) ("find the variance" of 2 4 3 1 4 5 2 3; the 1-Variable Comment gives sigma^2 and s^2): VARIANCE, VARIAN,
   VARIANC, VARIANCES list the 1-Variable row first, VARIANCE dtable() and cpdf() second and third (they were first and
   second: dtable() needs probabilities, Q17 gives none); VAR, VARI, VARIA (the label's "1-Variable"), VARIABLE and VARIED
   keep their page; EXE, also from HOME (the novice's keys); + off: no row. Q17's eight values through the row's lines from
   HOME (Statistics, List 1, Results tab): n=8, mean 3, sigma x and sx as python's statistics gets them, whose squares are the
   mark scheme's 1.5 (divide by n) and 12/7 (AWRT 1.7); TOOLS > Comment then opens these data's Comment.
19. Jun25 Q13 (r = 0.47: which of four scatter diagrams): SCATTER, SCAT, SCATT list the Correlation row first (No Match
   before); SC and SCA keep vangle() first ("scatter" is only inside a key word), DIAGRAM, POSITIVE, NEGATIVE, PRODUCT,
   MOMENT, COEFFICIEN (Paper 1/2 words) never list it; EXE, also from HOME (SCATTER, CORRELATIO); + off: no row. The four
   diagrams as their dots read from the paper (page 20), r by python's statistics.correlation: the lines' sign rule matches
   every diagram, and 0.47 through the lines (r>0: rise; not near 1, so not strong (line): scattered) picks the bottom right one,
   the mark scheme's B1 (python: the diagram whose r is nearest 0.47); Jun23 Q10 still from the same line (5.).
20. Jun25 Q18(a) (X ~ N(5.7, 1.2^2), quartiles a and b: the interquartile range, no data): INTERQUART, IQR, QUARTILE EXE
   show the 1-Variable row's lines with "IQR = Q3 - Q1" (OUTLIER, VARIANCE the same), also from HOME (INTERQUART, the row
   first); + off: no row. Q18(a) from HOME: Normal's Find form gives a and b (P(X<x) = 0.25, and 1 - 0.25 = 0.75 by the
   "1 = P(A) + P(A')" row) as python's NormalDist; the line's Q3 - Q1 (Q1 the lower, Q3 the upper quartile: the box plot
   row's order) gives b - a = 1.6188, in the mark scheme's [1.6, 1.62], and 2(5.7 - a) agrees.
21. Jun25 Q19 (a Venn diagram of probabilities: P(X) = P(Y) = 0.38, P(X u Z) = 0.5, P[(X u Y)'] = 0.35, X and Z mutually
   exclusive; X only 0.27 and outside 0.3 printed): from HOME, MUTUALLY, GIVEN, INDEPENDE EXE and PROBABILIT EXE ("all of A",
   its total 1), DOWN to "1 = P(A) + P(A')" EXE ("Probabilities (table, Venn) add to 1"); the symbols in the Venn row's words;
   (a) 0.5 - 0.38 = 0.12; (b) each blank filled from a fact with one blank left ("all of" the event is its regions added):
   0.11, 0.2, 0.07, 0.05, every fact holds and the six add to 1; (c) 0.11 + 0.07 = 0.18; (d) 0.57 / (1 - 0.12) = 57/88;
   (e) 0.38 x 0.12 = 0.0456 not= 0.07, as the mark scheme and as counting 100 outcomes.
22. Jun19 Q17(c) (brownies baked in batches of 13; P(no more than 3 of a batch are under 35 g), the binomial not named):
   NOMORETHAN, MORE, MORETHAN, ATMOST, BATCH, BATCHES list the Binomial row first (No Match before); the words are only
   inside a key word, so N, NO, AT, BA keep their Paper 1/2 commands on page 1, INDEPENDE never lists it, ATLEAST lists it
   second, after #46's row (Nov20 Q18(a)(iii), 31), and BINOMIAL keeps it second; EXE (and BINOMIAL DOWN EXE), also from
   HOME; + off: no row. From HOME: (b)(ii)'s p from Normal (X<=) 35 with (a)'s mu and sigma (python from P(X < 30) = 0.1,
   P(X > 32.5) = 0.8), then line 1's "x out of n" with 3 out of 13 on Binomial's x and Numtrial (default tail X<=) gives
   P(X<=3) = 0.2938686736 as python's math.comb, the mark scheme's 0.294; line 1's TOOLS > Conditions then shows
   X~B(13, p) and n=13 (the M1's model).
23. Jun19 Q13(c)(i) (30 attempts a day, P(fall) = 0.2, B(30, 0.2); P(at least 5 falls on each of 5 days)): EACH, EAC list
   the Independent events row first (No Match before); "each" is only inside a key word, so EA keeps parea() first and
   linmodel() on page 1, E keeps expand() first; INDEPENDE, BOTH, EVENT as before, ATLEAST never lists it, EVERY
   (Jun22 Q15's "every 100th"), CONSECUTIV, DAYS never list it; EXE, also from HOME; + off: no row. From HOME: (b)(ii)'s
   P(X>=5) from Binomial (Tail (X>=) by its text, x 5, Numtrial 30, p 0.2) as python's 1 - P(X<=4) (math.comb); line 1's
   rule "and so on" for the question's 5 days, five factors typed in Calculate, gives 0.2291402504 as python with that p
   (0.2291402503 with the exact p), the mark scheme's 0.745^5 = 0.229.
24. Jun19 Q14 (120 teachers, 50 / 40 / 30 by exercise level; a table of four health issues by level, where a teacher can
   have several or none, so its cells add to 114 and the Low column to 65): from HOME, PROBABILIT EXE (the counts row: "total
   (everyone)"), GIVEN EXE, MUTUALLY EXE ("P(A and B) = 0: none in both"); + off: no row. (a)(i) 10 / 120, (a)(ii)
   (9 + 2 + 1) / 120, the total the stem's 120 teachers (a bare total read off the table would be 114); (a)(iii)
   (38/120) / (50/120) = 38/50 with the stem's 50 (the Low column's 65 gives 38/65, M1 only); (b) none in both would need
   14 + 38 = 52 of the 50 low-exercise teachers (14/50 + 38/50 = 26/25 > 1), as the mark scheme and as counting 120 teachers
   built from the table (at least 2 of the 50 have both).
25. Jun19 Q16(c) (at the 10% significance level H0 is rejected; with reference to the 10% level, why there may be no change):
   from HOME, LEVEL and SIGNIFICAN EXE give the Hypothesis Test row, line 2 now "Hypothesis Test; level: Which Test?"; + off:
   no row. Then as the lines say, from HOME: Statistics, Setup tab, top row > Hypothesis Test (by its text), a 1-Sample Z Test
   with (b)'s numbers and the question's 10% as Level (the Level row found by its text) rejects H0 (p as python's NormalDist,
   < 0.1). (c) has no numbers: Which Test?, the place line 2 names, is on the Setup tab's TOOLS, whose default form gives "No
   data"; its row for the question's "mean" (by its text) ends "Significance level: / 3. __%: a __% chance of rejecting H0
   when it is true (in error)", with the question's 10 the mark scheme's E1 E1 ("a 10% chance of rejecting null hypothesis
   in error"). After the run, the Results tab's TOOLS > Assumptions says it with the 10: "6. 10%: a 10% chance ...".
26. Jun19 Q10 (a scatter diagram of seven crosses falling almost on a line: moderate or strong, positive or negative): from
   HOME, CORRELATIO lists the Correlation row first, EXE: line 2 "Near 1, -1: strong (line); 0: scattered"; STRONG, MODERATE
   (the options' words) find nothing, the question's word is the way in; + off: no row. The crosses as read from the paper
   (page 12), r by python's statistics.correlation (-0.99): they fall (line 1: r<0) and lie on a line (line 2: strong), so of
   the four options the lines pick strong negative, the mark scheme's B1; the 2-Variable Comment from HOME on the crosses
   says "Strong negative correlation" too (its Strong is |r| >= 0.7).
27. Nov21 Q14 (P(A n B) = 0.1, P(A' n B') = 0.2, P(B) = 2P(A); (a) P(A), (b) P(B | A), (c) independent?): from HOME, EVENTS
   (the question's only word) lists Independent events, the Venn row, then the addition rule's row; UNION lists it under the
   Venn row; NEITHER, ADDITION, TWOEVENTS first, OR above factor(); P, A, B, N, NE, E, O, U, UN, UNI, AD, TWO, AND, NOT and the
   Jun19/Jun23/Jun24/Jun25 routes' words (MUTUALLY, GIVEN, VENN, PROBABILIT, INDEPENDE) never list it; EXE, also from HOME;
   + off: no row. Q14 worked through the lines: the givens in the Venn row's words, (a) 1 - 0.2 = 0.8 = P(A) + 2P(A) - 0.1,
   typed into Equation > Solver from HOME: A=0.3; (b) the Conditional row with A and B swapped, 0.1 / 0.3 = 1/3 (Calculate's
   FORMAT gives the 1/3 the mark scheme needs); (c) 0.3 x 0.6 = 0.18 not= 0.1, not independent, as the mark scheme, python
   (the only P(A) whose Venn regions leave 0.2 outside) and counting 10 outcomes; line 1 with P(A and B) = 0 is Mutually
   exclusive's rule.
28. Nov21 Q11 (X ~ B(n, p), mean 225, variance 144; circle p: 0.36, 0.6, 0.64, 0.8), with Jun24 Q15(a)(b) and Jun19 Q13(a)
   (the mean and variance of a binomial given only as B(n, p)): from HOME, MEAN lists the Binomial row third (1-Variable and
   Jun24 Q14(b)'s sums row keep first and second), B (the critique's first word) keeps it fourth; ME, MEA, VAR never list it,
   and VARI.. VARIANCES don't either (no "variance" key: with Casio's Variance() and Population Variance, VARIA's frequencies
   row would leave the real OS's page); DOWN to it by its text, EXE: "x out of n. Its TOOLS > Conditions:" / "mean, variance,
   assumptions"; + off: no row. Then what the lines say, from HOME: Distribution, Binomial, TOOLS, Conditions with
   the form's defaults: lines 7 and 8 (np, np(1-p)) and under them "So 1-p=variance/mean, p=1-variance/mean"; the line with the
   question's 225 and 144 gives 1-p = 16/25 (0.64, the printed wrong choice) and p = 9/25 = 0.36, the mark scheme's B1, the
   only choice (python) with a whole n and np(1-p) = 144; the form with n = 225/0.36 = 625 and 0.36 shows mean 225 and
   variance 144.
29. Nov21 Q16 (the discrete random variable X has the probability function c(7 - 2x) for x = 0..3, k for x = 4; (a) show
   16c + k = 1, (b) P(X >= 3) = 5/8: c and k) and Jun23 Q15(b) (a table of the probability distribution of N with 0.9k,
   0.4k, 1.7k; P(1 <= N < 5)): from HOME, DISCRETE (DISC.., the stem's first word) lists the Discrete row first, above
   dtable(); DISTRIBUTI third (Normal, Binomial, the row), above dtable(); RANDOMVARI (No Match before) lists it; D keeps
   diff() and dsolve() on page 1, DI diff() first; TABLE, PROBABILIT, FUNCTION never list it; EXE: "Its 9th row, Discrete
   (Table): / x and P(X=x) (letters: k, or c and k)"; + off: no row. Then what the lines say, from HOME: Distribution's 9th
   row opens Discrete (Table) (x, P(X=x)); Q16's function typed as python works it out (7c, 5c, 3c, c, k) with Find From = 3
   gives "16c+k=1" (a) and P(X>=3) = c+k; set to the question's 5/8, the two in Equation > Simultaneous give X = 0.025, Y = 0.6,
   python's c = 1/40, k = 3/5 (b); Q15(b)'s table with Find P(From<=X<To), 1, 5 gives k = 2/25 and 181/250 = 0.724, as python
   and the mark schemes.
30. Nov21 Q18(a)(i) (X ~ N(372, 3.5^2), "equal to 372 grams"), Jun19 Q17(b)(i) ("P(X not= 35)"), Jun23 Q14(a) ("not equal
   to 24 500 kg"), Jun19 Q17(a) and Nov21 Q18(b) (Normal's Find items): from HOME, NORMAL (and NORMA) lists the row that names
   Normal's TOOLS items on page 1 under the Normal row (second here; third on the real OS, after Casio's Norm()), above
   Casio's Inverse Normal; NOTEQUAL (No Match before) first; N, NO, X, K, Q, EQUAL, STANDARD, MEAN,
   DISTRIBUTION never list it on page 1; EXE: "=, not=: Normal TOOLS / Conditions: P(X=a) = 0, P(X not= a) = 1 / Find mu and
   sigma; Find x, P, mu or sigma"; + off: no row. Line 1 gives the three B1s (0, 1, 1), as the mark schemes and python (a
   Normal's P(a-h < X < a+h) goes to 0 with h); the lines' items are Normal's TOOLS items, and from HOME each by its text:
   Conditions with 372, 3.5 says the same for X~N(372, 3.5^2); Find mu and sigma with Jun19 Q17(a)'s values (the second P
   "greater than", picked by its text) gives mu 37.28, sigma 5.683, and with Nov21 Q18(b)(ii)'s 339.55, 3.289; Find x, P, mu
   or sigma with Nov21 Q18(b)(i)'s gives z = 1.96: python's NormalDist and the mark schemes' ranges.
31. Nov20 Q18(a) (shirts with defects packed in boxes of 30 at random; P(exactly 5 with a colour defect), P(fewer than 15
   with a sewing defect), P(at least 20 without a fabric defect); the binomial not named), from HOME: EXACTLY, FEWERTHAN,
   BOXES (No Match before) list the Binomial row first; ATLEAST lists it second (#46's row first), FEWER after solve(), BOX
   after the Box plot row, EXACT after solve() and trigexact(); E, EX, F, FE, AT, BO, PROBABILIT never list it, and keep
   their first rows; NOMORETHAN, BINOMIAL as before; EXE (DOWN to it by its text for ATLEAST, FEWER); + off: no row. Then
   what the lines say, from HOME: line 1's "x out of n" with the question's counts out of a box of 30 on the label's
   Distribution > Binomial (by its text), the Tail row by the question's word ((X=) for exactly, "(X<) fewer than", (X>=)
   for at least), p from the question's table, (iii)'s from "do not have" with the "1 = P(A) + P(A')" row's 1 - P(A) typed
   in Calculate (0.7): P(X=5) = 0.1047284747, P(X<15) = P(X<=14) = 0.8246309465, P(X>=20) = 0.7303703863, as python's
   math.comb with exact fractions, in the mark scheme's ranges.
32. Nov20 Q12(a) (box plots of CO2 emissions: London 39, 119, 142, 168, 346; North West 13, 118, 129, 155, 356; one comparison
   of central tendency and one of spread), from HOME: TENDENCY and CENTRAL TENDENCY (No Match / circle() before) list the
   Compare row alone, COMPARISON, COMPARISONS, SPREAD first; CENTRAL keeps circle() and circle3() first and second and lists it
   third, TEND keeps limit() first ("tends to"), CEN Population first and circle() above it (the real OS has Casio's
   Percent() between), CENTRE never lists it; BOX, MEDIAN, IQR, RANGE
   keep their first rows and don't list it; EXE (CENTRAL: DOWN to it by its text), also BOX EXE; + off: no row. Then the lines
   with the plot: the statistic after each slash is the box plot's (Med, one of the Box plot row's five names; the IQR from
   the bracket's Q3-Q1 with those names), so London's median 142 > 129 is higher on average and London's IQR 168 - 119 = 49
   > 155 - 118 = 37 is more spread, the mark scheme's E1 E1 (median only; IQR, not the range, whose 307 < 343 points the
   other way), also typed in Calculate from HOME; and the same rule's data statistics (before the slash) still give Jun24
   Q14(c) (Village A: sums 945000, 2607500000, n 350 -> 2700, 400; Village B 3100, 325) and Jun25 Q20(d) (2000: N(0.41,
   0.07^2), 2010: N(0.36, 0.09^2)) the mark schemes' groups, with "on average" and "spread" in the sentences.
33. Nov20 Q13 (200 teachers, 109 secondary; (c) "select three different teachers at random ... all three chosen are
   secondary"), from HOME: CHOSEN lists the counts row first and "2+ picks without replacement" second; WITHOUT, WITHOUTREP,
   WITHOUT REPLACEMENT, PICKS (No Match / the put-back row before) list it first; REPLACE, REPLACEMENT keep the put-back row
   first and list it; WITH REPLACEMENT, BACK, PUT BACK keep the put-back row (BACK, PUT BACK never list this one); N, NO, NOT,
   PUT, DIFFEREN, DIFFERENT, ONE, RANDOM never list it; EXE (DOWN to it by its text); + off: no row. Then the lines: line 1
   names the question's case ("Different ones") and a of n (109 of 200), line 2's three factors with them give 109/200 x
   108/199 x 107/198 = 34989/218900 = 0.1598 (python's C(109,3)/C(200,3); the mark scheme's M1 A1, not the refused
   (109/200)^3), also typed in Calculate from HOME; by counting on 40 random boxes, line 2 is P(all A) for 1-3 picks kept
   out and the put-back row's P(A) x P(A) for 2 put back, each wrong for the other case. Q13(a), (b): CHOSEN EXE still opens
   the counts row (18/25, 153/200), GIVEN EXE the Conditional row (47/56, also typed in Calculate).
34. Nov20 Q17(a)(i) (X "is normally distributed with mean 8 hours and standard deviation 1.5 hours"; "Find P(X not= 8)"), from
   HOME: NORMALLY, the stem's word, lists the Normal row first and item 30's row second (the Normal row only before), on the real
   OS too; the novice's keys HOME CATALOG NORMALLY DOWN EXE give its three lines, and line 1's P(X not= a) = 1 is the mark
   scheme's B1 1 (python: N(8, 1.5^2), 1 - P(8-h < X < 8+h) -> 1). NORMAL, NORMA, NOTEQUAL, EQUAL keep item 30's places.
35. The Conditional row's line 2, "= A that are also B / everyone in B" (line 1 in counts), from HOME (GIVEN EXE), with each
   question's words: Jun19 Q14(a)(iii) stress teachers who are also Low, 38, over everyone in Low, the stem's 50 teachers (the
   Low column adds to 65: issues, not people), 0.76, typed in Calculate; Jun23 Q13(b) the both-bronze picks that are also
   at-least-one picks are all of them, so the top is P(both) = 0.04 (not BOTH's product 0.04 x 0.36), over 0.36 = 1/9, as
   counting 100 picks, the novice's 0.04 / 0.36 typed in Calculate; Nov20 Q13(b) 47 / 56 (each teacher in one column);
   for every pair of events on six outcomes it is line 1, and A inside B gives P(A) / P(B).
Prints 'passed N of M'."""
import functools, math, os, random, re, statistics, subprocess, sys
from concurrent.futures import ThreadPoolExecutor
from fractions import Fraction
from itertools import combinations, product
HERE = os.path.dirname(os.path.abspath(__file__))
os.chdir(HERE)
SIM = os.environ.get('COST_SIM', '../sim/build/sim')
VERB = '-v' in sys.argv
MU, SG, DIV = '\xe6\x4b', '\xe6\x51', '\xb9'

passed = total = 0
def check(name, ok, info=''):
    global passed, total
    total += 1
    passed += bool(ok)
    if not ok or VERB: print('%-4s %s %s' % ('ok' if ok else 'FAIL', name, info))

LETTER = dict(zip('ABCDEFGHIJKLMNOPQRSTUVWXYZ', 'XTT FRAC SQRT POW SQUARE EXP COMMA SIN COS TAN LPAR RPAR 7 8 9 4 5 6 MUL DIV 1 2 3 PLUS MINUS 0'.split()))
SEARCH = lambda w: 'HOME OK SHIFT CATALOG ' + ' '.join(LETTER[c] for c in w[:10])

def run(keys, vanilla=False, maths=False):
    e = dict(os.environ)
    for k in ('SIM_VANILLA', 'SIM_APP', 'SIM_MATHLOG'): e.pop(k, None)
    e.update(SIM_APP='os', SIM_TEXTLOG='1')
    if vanilla: e['SIM_VANILLA'] = '1'
    if maths: e['SIM_MATHLOG'] = '1'      # Calculate's answers are maths, not text
    p = subprocess.run([SIM] + keys.split(), capture_output=True, timeout=60, env=e)
    log = p.stderr.decode('latin-1')
    last = log[log.rfind('KEY '):] if 'KEY ' in log else log
    out = []                                # (x, y, text) drawn after the last key
    for l in last.split('\n'):
        m = re.match(r'(?:TEXT|MATH) (-?\d+) (-?\d+) (.*)$', l)
        if m:
            t = re.sub(r'\\x([0-9a-f]{2})', lambda g: chr(int(g.group(1), 16)), m.group(3))
            out.append((int(m.group(1)), int(m.group(2)), t))
    return out

rows = lambda d: [t for x, y, t in sorted(d, key=lambda r: r[1]) if x == 44 and y >= 72]   # the search list
said = lambda d: [t for x, y, t in d]

NORMAL, BINOM, HYP = 'Normal  Distribution', 'Binomial  Distribution', 'Hypothesis Test'
# the route to the test (Statistics, Setup tab, top row > Hypothesis Test); Jun19 Q16(c), from the mark scheme ("a 10% chance
# of rejecting null hypothesis in error"): the level's meaning is on the form's TOOLS > Which Test?, which the line names
HYP2, HYP3 = 'Statistics, Setup tab: top row >', 'Hypothesis Test; level: Which Test?'
ONEVAR, SAMP = 'Mean, SD, quartiles  1-Variable', 'Sampling methods'
PMCC, MUTEX, GIVEN = 'Correlation r (pmcc)', 'Mutually exclusive', 'Conditional: P(A given B)'
# Jun19 Q14(a)(iii), Jun23 Q13(b), written from the mark schemes: 38 of the stem's 50 Low teachers (the Low column adds to 65);
# P(both bronze) / P(at least one), the both-bronze picks being at-least-one picks too. Line 2 is line 1 in counts
GIVEN2, GIVEN3 = 'P(A given B) = P(A and B)%sP(B)' % DIV, '= A that are also B %s everyone in B' % DIV
# Jun19 Q14(b), written from the mark scheme (14 + 38 = 52 > 50): mutually exclusive means nobody in both
MUTEX2, MUTEX3 = 'P(A and B) = 0: none in both', 'P(A or B) = P(A) + P(B)'
# Jun23 Q10 (the bounds) and Jun25 Q13 (the sign and the spread), written from the mark schemes: -6/5 is outside -1 to 1;
# r = 0.47 is the rising, scattered diagram. Jun19 Q10, from its mark scheme (strong negative): crosses in a line are strong
PMCC2, PMCC3 = 'r is -1 to 1 only; r>0: rise, r<0: fall', 'Near 1, -1: strong (line); 0: scattered'
VANGLE = 'vangle()  Angle Between Vectors'
# Jun22 Q18(c), Jun24 Q14(b), written from the mark schemes: x-bar = sum x / n, sigma = root(Sxx / n), Sxx either form
XB, SUMG, SQ2, ROOT = '\xc2', '\xe5\x51', '\xe5\xc2', '\x86'
SUMS = 'Mean, SD from sums'
SUMS2 = '%s = %sx %s n,  %s = %s(Sxx %s n)' % (XB, SUMG, DIV, SG, ROOT, DIV)
SUMS3 = 'Sxx = %s(x-%s)%s or %sx%s - (%sx)%s %s n' % (SUMG, XB, SQ2, SUMG, SQ2, SUMG, SQ2, DIV)
# Jun22 Q16(c), Q18(b)(iii), written from the mark scheme: P(C) x P(T) compared with P(C and T); 0.335 squared
TIMES, INDEP, BINTERM = '\xa9', 'Independent events', 'Binomial  Expansions'     # crif1: our Paper 1 route (binterm()'s job)
# Jun19 Q13(c)(i), written from the mark scheme (0.745 to the power 5): the rule goes on past two events; the two-event
# checks (Jun22, Jun23, Jun24, Jun25) read the formula before ", and so on"
SOON = ', and so on'
INDEP2, INDEP3 = 'P(A and B) = P(A) %s P(B)%s' % (TIMES, SOON), 'If not equal: not independent'
# Jun22 Q18(d), written from the mark scheme: the bigger mean is higher "on average", the bigger SD "more varied"/"spread".
# Nov20 Q12(a), from its mark scheme: a box plot gives the median ("must use median only") and the IQR = Q3 - Q1 (range/IQR/SIQR)
CMP, MEANVAL = 'Compare two groups', 'meanval()  Mean Value of f'
CMP2, CMP3 = 'Bigger mean/Med: higher on average', 'Bigger SD/IQR (Q3-Q1): more spread'
# 'Bigger <the data's statistic>/<the box plot's> [(<how, from the plot's names>)]: <what that group is>'
CMPRULE = r'Bigger (\w+)/(\w+)(?: \(([^)]*)\))?: (.+)$'
# Jun22 Q11, written from the question and mark scheme: in N(mu, sigma^2) the 2nd number is the variance, the SD its root
NRM2 = 'N(%s, %s%s): %s = mean, %s%s = variance,' % (MU, SG, SQ2, MU, SG, SQ2)
NRM3 = '%s = standard deviation = %s(2nd)' % (SG, ROOT)
# Jun22 Q12, written from x_statnotes' skew rule and the mark scheme: the plot's five lines named, Q3-Med against Med-Q1
BOXP, VMEET = 'Box plot: min, Q1, Med, Q3, max', 'vmeet()  Lines Meet?'
BOXP2, BOXP3 = 'Q3-Med > Med-Q1: positive skew', '<: negative skew, =: symmetrical'
# Jun22 Q15(a), written from the mark scheme: the population is the group the sample is taken from, named by its list
POPN, POPN2, POPN3 = 'Population (census: all of it)', 'Whole group the sample is from:', 'all ___ on the list (sampling frame)'
# Jun22 Q16(b)(i), (c), written from the mark scheme: P = number / total (101/240; 153/240, 45/240, 21/240); Jun25 Q19(b):
# P(X) is every number inside circle X (0.27 + 0.11 = 0.38); Jun19 Q14 (10/120, 12/120): the total counts everyone once, the
# question's 120 teachers, not the 114 the table's cells add to
PCNT, DTABLE = 'Probability from counts (table)', 'dtable()  Discrete Table E, Var'
PCNT2, PCNT3 = 'P(A) = all of A %s total (everyone)' % DIV, 'P(A and B) = number in both %s total' % DIV
# Jun23 Q13, written from the mark scheme: at least one = 1 - none (1 - 0.8 x 0.8); same type = both bronze + both silver;
# the coin put back, so both bronze = 0.2 x 0.2 (three facts, two lines: the at-least rule is in the label)
ALO, LEASTN, INVERSE = 'At least 1 = 1 - P(none); same type', 'leastn()  Least n (At Least One)', 'inverse()  Inverse Function'
ALO2, ALO3 = 'Same type: P(both A) + P(both B)', 'Put back: P(both A) = P(A) %s P(A)' % TIMES
# Jun24 Q13, Q18(a): the symbols in words. Cap and cup are Casio's own codes (fx-9860G/fx-CG table: E6 C4, E6 C3)
CAP, CUP, FNRANGE, BINOMT = '\xe6\xc4', '\xe6\xc3', 'fnrange()  Range on Interval', 'binomtest()  Binomial Test'
VSYM = '%s %s \' |  Venn symbols' % (CAP, CUP)
VSYM2, VSYM3 = 'A%sB: A and B (both);  A%sB: A or B' % (CAP, CUP), "A': not A;  P(A|B): P(A given B)"
# Nov21 Q14, written from the mark scheme (P(A u B) = P(A) + P(B) - P(A n B), P(A u B) = 0.8 from P(A' n B') = 0.2): the
# addition rule and "neither", with the paper's A' kept and its cap and cup in the Venn row's words
ORR = '%s: P(A or B), neither' % CUP
ORR2, ORR3 = 'P(A or B) = P(A) + P(B) - P(A and B)', "P(A or B) = 1 - P(A' and B'): neither"
# Jun24 Q12: a frequency table; Casio's Setup row "1Var Freq" and its choice "List" by name (read from the Setup screen)
FREQT, FREQT2, FREQT3 = '1-Variable: frequencies in List 2', 'Setup tab: 1Var Freq > List > 2,', 'then Results tab: TOOLS > Comment'
# Jun24 Q18: a table of probabilities; its total for the counts row, and the complement for (a)(ii)'s 1 - P(G n H). Jun25
# Q19: a Venn diagram of probabilities adds to 1 too (0.27 + 0.11 + 0.2 + 0.07 + 0.05 + 0.3)
TOT1, TOT2, TOT3 = "1 = P(A) + P(A')", 'Probabilities (table, Venn) add to 1,', "so P(A') = P(not A) = 1 - P(A)"
# Jun25 Q16: a histogram with no scale; why density, the skew, the count from a to b, why only an estimate
HIST1, HIST1B, HIST1C = 'Histogram: frequency density', 'Used as the class widths differ', 'Long tail on the left: negative skew'
HIST2, HIST2B, HIST2C = 'Histogram: number from a to b', '= total %s bar squares a to b %s all' % (TIMES, DIV), 'An estimate: exact values unknown'
CPDF, MACL = 'cpdf()  Continuous pdf E, Var', 'Maclaurin  Expansions'
# Jun25 Q17(b): the 1-Variable row's lines, the route to its Comment (sigma^2 and s^2 there); Jun25 Q18(a), written from the
# mark scheme (b - a): the interquartile range of quartiles given without data
ONEVAR2, ONEVAR3 = 'Statistics: data in List 1, Results:', 'TOOLS > Comment;  IQR = Q3 - Q1'
# Jun19 Q17(c): the Binomial row says when it applies ("no more than 3 brownies in a batch of 13": 3 out of 13); its label
# names the app. Nov21 Q11, Jun24 Q15(a)(b), Jun19 Q13(a): the mean and the variance (np, np(1-p)) are at TOOLS > Conditions,
# with the assumptions (Jun22 Q14(a), Jun23 Q12(a): ASSUMPTION)
BINOM2, BINOM3 = 'x out of n. Its TOOLS > Conditions:', 'mean, variance, assumptions'
# Nov21 Q16, Jun23 Q15(b): where the screen is (Distribution's 9th row, Discrete (Table)), what goes in it (its two
# columns' headings), and the letters the two questions use (Jun23 k; Nov21 c and k)
DTD, DTD2, DTD3 = 'Discrete  Distribution', 'Its 9th row, Discrete (Table):', 'x and P(X=x) (letters: k, or c and k)'
# Nov21 Q18(a)(i) (B1 0), Jun19 Q17(b)(i) and Jun23 Q14(a) (B1 1), from the mark schemes: a Normal variable is continuous, so
# P(X = a) = 0 and P(X not= a) = 1; Jun19 Q17(a), Nov21 Q18(b): Normal's other TOOLS items, by the names TOOLS shows
NE = '\x11'      # Casio's not-equal
NTL = '=, %s: Normal TOOLS' % NE
NTL2, NTL3 = 'Conditions: P(X=a) = 0, P(X%sa) = 1' % NE, 'Find %s and %s; Find x, P, %s or %s' % (MU, SG, MU, SG)
DIFF, LE, GE = 'diff()  dy/dx: Differentiate', '\x10', '\x12'      # Casio's <= and >=
# 1. (word, row, how): 'first', 'second', 'listed', or a command's row it must be above
LIST = [
    ('CORRELATION', PMCC, 'first'), ('PMCC', PMCC, 'first'),                              # Q10
    ('MUTUALLY', MUTEX, 'first'), ('EXCLUSIVE', MUTEX, 'first'),                          # Q11
    ('SIGNIFICANCE', HYP, 'first'), ('SIGNIFICANCE', HYP, 'binomtest()  Binomial Test'),  # Q14(b), Q17
    ('HYPOTHESIS', HYP, 'first'), ('TEST', HYP, 'binomtest()  Binomial Test'), ('LEVEL', HYP, 'first'),
    ('EVIDENCE', HYP, 'first'), ('INVESTIGATE', HYP, 'first'),
    ('NORMAL', NORMAL, 'first'), ('NORMALLY', NORMAL, 'first'), ('DISTRIBUTED', NORMAL, 'first'),   # Q14, Q16
    ('DISTRIBUTION', NORMAL, 'dtable()  Discrete Table E, Var'),
    ('DEVIATION', ONEVAR, 'first'), ('DEVIATION', NORMAL, 'second'), ('STANDARD', NORMAL, 'second'),   # Jun22 Q11: DOWN EXE
    ('MEAN', ONEVAR, 'first'), ('MEAN', ONEVAR, 'meanval()  Mean Value of f'), ('SD', ONEVAR, 'first'),
    ('MEDIAN', ONEVAR, 'first'), ('QUARTILE', ONEVAR, 'first'), ('INTERQUARTILE', ONEVAR, 'first'),   # Q15(a)
    ('IQR', ONEVAR, 'first'), ('OUTLIER', ONEVAR, 'first'),
    ('SAMPLING', SAMP, 'first'), ('SAMPLE', SAMP, 'first'), ('QUOTA', SAMP, 'first'),     # Q15(c)(ii)
    ('STRATIFIED', SAMP, 'first'), ('OPPORTUNITY', SAMP, 'first'),
    ('GIVEN', GIVEN, 'first'), ('CONDITIONAL', GIVEN, 'first'),                           # Q13(b)
    ('BINOMIAL', BINOM, 'listed'), ('ASSUMPTION', BINOM, 'first'),                        # Q12(a), Q17
    # Jun22 Q18(c): the novice's words; ESTIMATE keeps the Trapezium Rule (Paper 1) below (crif1: our screen, not trap()); MEAN, SD keep 1-Variable first
    ('ESTIMATE', SUMS, 'first'), ('ESTIMATE', 'Trapezium Rule  Equation', 'listed'), ('ESTIMATES', SUMS, 'first'),
    ('SUMMARISED', SUMS, 'first'), ('SUMMARY', SUMS, 'first'), ('SXX', SUMS, 'first'), ('UNBIASED', SUMS, 'not listed'),
    ('SUMS', SUMS, 'listed'), ('MEAN', SUMS, 'listed'), ('MEAN', ONEVAR, SUMS), ('SD', SUMS, 'listed'), ('MEAN', SUMS, 'second'),
    # Jun24 Q14(b) "standard deviation": 1-Variable keeps first, the row third, after Normal (Jun22 Q11's only words: its
    # DOWN EXE); Q14's route is MEAN (second, above); seriesx() (its Maclaurin "standard") kept
    ('STANDARD', ONEVAR, 'first'), ('STANDARD', SUMS, 'third'), ('DEVIATION', SUMS, 'third'),
    ('STANDARD', 'se  Standard Error', 'listed'),     # crif1: our main's first row for STANDARD (seriesx() is not on its first screen)
    # Jun22 Q16(c), Q18(b)(iii): the novice's words; binterm() (Paper 1's "term independent of x") one row down
    ('INDEPENDE', INDEP, 'first'), ('INDEPENDE', BINTERM, 'second'), ('INDEPENDENT', INDEP, 'first'),
    ('INDEPENDENT', BINTERM, 'second'), ('BOTH', INDEP, 'first'),
    # Jun22 Q18(d): the novice's words and the mark scheme's; AVERAGE keeps meanval() one row down
    ('COMPARE', CMP, 'first'), ('COMPARISON', CMP, 'first'), ('SPREAD', CMP, 'first'), ('VARIED', CMP, 'first'),
    ('VARIATION', CMP, 'first'), ('CONSISTENT', CMP, 'first'), ('AVERAGE', CMP, 'first'), ('AVERAGE', MEANVAL, 'second'),
    # Jun22 Q12: the question's words and the novice's; SKEW keeps vmeet() (Paper 1's skew lines) one row down
    ('SKEWED', BOXP, 'first'), ('SKEWNESS', BOXP, 'first'), ('SYMMETRICA', BOXP, 'first'), ('BOX', BOXP, 'first'),
    ('BOXPLOT', BOXP, 'first'), ('PLOT', BOXP, 'first'), ('SHAPE', BOXP, 'first'), ('WHISKER', BOXP, 'first'),
    ('SKEW', BOXP, 'first'), ('SKEW', VMEET, 'second'),
    # Jun22 Q15(a): the question's word and the two that go with it (a census takes all of it; the list is the frame)
    ('POPULATION', POPN, 'first'), ('CENSUS', POPN, 'first'), ('FRAME', POPN, 'first'), ('POP', POPN, 'first'),
    # Jun22 Q16(b)(i), (c): the question's words; dtable() (a distribution's table) one row down, rth(), cpdf() kept; since
    # Jun24 Q18's row, dtable() is fourth and leastn() on PROBABILIT's second page (PGDOWN, checked in 16)
    # crif1: on our tree Casio's Probability rows come next for these words (main: Binomial Probability first)
    ('PROBABILIT', PCNT, 'first'), ('PROBABILIT', 'Binomial Probability', 'fourth'), ('PROBABILIT', 'ChiPD(,)  \xe6V\xe5\xc2 Probability Density', 'listed'),
    ('PROBABILIT', LEASTN, 'not listed'), ('CHOSEN', PCNT, 'first'), ('TOTAL', PCNT, 'first'),
    ('RANDOM', PCNT, 'first'), ('RANDOM', 'Ran#  Random Number (0 to 1)', 'second'), ('RANDOM', 'Random Integer (n to m)', 'listed'),
    ('TABLE', PCNT, 'first'), ('TABLE', DTABLE, 'second'), ('COUNTS', PCNT, 'first'),
    # Jun23 Q13: the question's phrases (typed whole or as one word); LEAST keeps leastn() (a different task) first; ONE, ON as before
    ('ATLEAST', ALO, 'first'), ('SAME', ALO, 'first'), ('TYPE', ALO, 'first'), ('SAMETYPE', ALO, 'first'),
    ('LEAST', LEASTN, 'first'), ('LEAST', ALO, 'second'), ('ONE', LEASTN, 'first'), ('ONE', INVERSE, 'second'), ('ON', 'rationalise()  Rationalise', 'first'),     # crif1: ON on our main
    # REPLACE (critique-jun23-B's word; REPLACED, "with replacement") first, BACK (the question's "places it back", only inside
    # "putback": added at the end) listed. The label's words are no "no", "both" or "put": P (its score-0 commands first), PUT,
    # NO, BOTH (Independent events first: checked above) and PLACES (Casio's decimal places row) don't have it on their page
    ('REPLACE', ALO, 'first'), ('REPLACED', ALO, 'first'), ('REPLACEMENT', ALO, 'first'), ('PUTBACK', ALO, 'first'),
    ('BACK', ALO, 'listed'), ('P', ALO, 'not listed'), ('PUT', ALO, 'not listed'),
    ('NO', ALO, 'not listed'), ('BOTH', ALO, 'not listed'), ('PLACES', ALO, 'not listed'),
    # Jun24 Q13, Q18(a): the questions' other words; PROBABILIT keeps the counts row first, EVENT Independent events first;
    # Paper 1/2's words and REGION keep their command first (the row is never listed for them: checked below)
    ('VENN', VSYM, 'first'), ('UNION', VSYM, 'first'), ('COMPLEMENT', VSYM, 'first'), ('SYMBOL', VSYM, 'first'),
    ('SYMBOLS', VSYM, 'first'), ('PROBABILIT', VSYM, 'second'), ('EVENT', INDEP, 'first'), ('EVENT', VSYM, 'second'),
    ('EVENTS', VSYM, 'second'), ('INTERSECTI', 'Lines and Points  Equation', 'first'), ('NOT', FNRANGE, 'second'), ('NOTATION', FNRANGE, 'second'),   # crif1: our main's order
    ('SET', FNRANGE, 'first'), ('REGION', BINOMT, 'second'), ('EVEN', 'nproof()  Proof: Odd, Even', 'second'),   # crif1: Area first, our nproof() name
    ('COMPLETE', 'compsq()  Complete Square', 'first'), ('UNIT', 'vmag()  Magnitude, Unit Vector', 'second'),   # crif1: UnitV() first on our main
    # Jun24 Q12: the table's heading and the question's words; 1-Variable ("data in List 1") stays first. F keeps factor()
    # (Paper 1) first (the label starts with a digit); INTER (on the way to INTERSECTI, INTERVAL), MEAN (meanval()) and
    # TABLE (the counts row, dtable()) don't have the row on their page
    ('FREQUENCY', FREQT, 'first'), ('FREQUENCIES', FREQT, 'first'), ('FREQ', FREQT, 'first'),
    ('INTERQUARTILE', FREQT, 'second'), ('IQR', FREQT, 'second'), ('QUARTILE', FREQT, 'listed'),     # crif1: Casio's Q1, Q3 are on our main's QUARTILE list
    ('F', 'factor()  Factorize', 'second'), ('INTER', FREQT, 'not listed'), ('MEAN', FREQT, 'not listed'),   # crif1: F: our Fixed-Point Iteration screen first on main
    ('TABLE', FREQT, 'not listed'),
    # Jun24 Q18: the question's "table of probabilities"; the counts and Venn rows keep first and second, the counts row and
    # dtable() first and second for TABLE. The label starts with a digit and "table" is only inside a key word, so P, PR,
    # PRO, TA (partfrac(), paramdiff(), Show That, statpts(): Paper 1/2) keep their page and never list it
    ('PROBABILIT', TOT1, 'third'), ('PROB', TOT1, 'third'), ('TABLE', TOT1, 'listed'), ('TABL', TOT1, 'listed'),   # crif1: our main lists Casio's Table Results above it
    ('P', 'paramdiff()  Parametric dy/dx', 'listed'), ('P', TOT1, 'not listed'), ('PR', 'diff()  dy/dx: Differentiate', 'first'),   # crif1: PR's first row on our main (Show That is not on its page)
    ('PRO', TOT1, 'not listed'), ('TA', 'statpts()  Stationary Points', 'listed'), ('TA', TOT1, 'not listed'),
    # Jun25 Q16: the question's words and the novice's. AREA, ESTIMATE (Paper 1/2's area, trap(), the sums row) never list the
    # rows; CLASS doesn't either: CLA keeps Maclaurin Expansions third. The rows are SC_SAY (after the commands), so "Histogram"
    # and the other words leave H, DEN, FR, W, SK's Paper 1/2 commands where they were
    ('HISTOGRAM', HIST1, 'first'), ('HISTOGRAM', HIST2, 'second'), ('HIST', HIST1, 'first'), ('HIST', HIST2, 'second'),
    ('WIDTH', HIST1, 'first'), ('WIDTHS', HIST1, 'first'), ('DENSITY', CPDF, 'fourth'), ('DENSITY', HIST1, 'listed'),   # crif1: Casio's PD rows first on our main
    ('FREQUENCY', HIST1, 'listed'), ('SKEW', HIST1, 'listed'), ('SKEWED', HIST1, 'listed'), ('SKEWNESS', HIST1, 'listed'),   # crif1: our main's rows above
    ('GROUPED', HIST2, 'first'), ('NUMBER', HIST2, 'listed'), ('CLASS', HIST1, 'not listed'), ('CLA', HIST1, 'not listed'),   # crif1: Casio's Random Number rows first; CLA lists nothing on our main
    ('AREA', 'Area  Equation', 'first'), ('AREA', HIST1, 'not listed'), ('AREA', HIST2, 'not listed'),   # crif1: our Area screen (NOV3FIX3)
    ('ESTIMATE', HIST2, 'not listed'), ('ESTIMATE', HIST1, 'not listed'),
    ('H', 'Hypergeometric Cumul Dist', 'listed'), ('H', 'factorthm()  Factor Theorem', 'listed'), ('H', HIST1, 'not listed'),   # crif1: our main's H page
    ('DEN', 'Identity()  Matrix Identity', 'first'), ('DEN', 'FPD(,,)  F Probability Density', 'listed'), ('FR', 'partfrac()  Partial Fractions', 'listed'),   # crif1: our main's DEN page
    ('W', 'Lower  Confidence Int Lower Limit', 'listed'), ('SK', HIST1, 'not listed'),   # crif1: our main's W page; SK lists nothing on main
    # Jun25 Q17(b): the question's word, its prefixes and plural list 1-Variable first; dtable() (a distribution's table) and
    # cpdf() one row down. VAR..VARIA already had the row first by its label, and keep their page; VARIABLE and VARIED
    # (Paper 1/2's words) too, VARIED (Compare two groups first, above) without the row
    # Nov21 Q11 lists the Binomial row by MEAN, not VARIANCE (below), so cpdf() keeps the real OS's page 1 after Casio's two
    ('VARIANCE', ONEVAR, 'first'), ('VARIANCE', DTABLE, 'listed'), ('VARIANCE', CPDF, 'listed'), ('VARIAN', ONEVAR, 'first'),   # crif1: Casio's Variance() and Population Variance sit second and third on our main
    ('VARIAN', DTABLE, 'listed'), ('VARIANC', ONEVAR, 'first'), ('VARIANCES', ONEVAR, 'first'),   # crif1: as VARIANCE
    ('VAR', ONEVAR, 'listed'), ('VAR', 'Variance()  Unbiased Variance', 'first'), ('VAR', FREQT, 'listed'), ('VARI', CMP, 'second'), ('VARIA', FREQT, 'listed'),   # crif1: VAR lists Casio's Variance() first on our main
    ('VARIABLE', ONEVAR, 'first'), ('VARIABLE', FREQT, 'second'), ('VARIED', ONEVAR, 'not listed'),
    # Jun25 Q13: the question's word lists the Correlation row (CORRELATION, PMCC above); "scatter" is only inside a key word,
    # so SC, SCA keep vangle() first. The other words of the question (Paper 1/2 routes) never list it, and keep their command
    ('SCATTER', PMCC, 'first'), ('SCAT', PMCC, 'first'), ('SCATT', PMCC, 'first'), ('SC', DTABLE, 'first'),   # crif1: our main's SC page is dtable() alone
    ('SC', PMCC, 'not listed'), ('SCA', PMCC, 'first'), ('SCA', VANGLE, 'not listed'), ('DIAGRAM', PMCC, 'not listed'),   # crif1: SCA lists nothing else on our main (no vangle() keys there)
    ('POSITIVE', PMCC, 'not listed'), ('NEGATIVE', PMCC, 'not listed'), ('NEGATIVE', 'rth()  r-th Success on Trial n', 'first'),
    ('PRODUCT', PMCC, 'not listed'), ('PRODUCT', 'diff()  dy/dx: Differentiate', 'first'), ('MOMENT', PMCC, 'not listed'),   # crif1: our main's PRODUCT page
    ('COEFFICIEN', PMCC, 'not listed'), ('COEFFICIEN', BINTERM, 'first'),
    # Jun19 Q17(c): the question's count words ("no more than 3", "batches of 13"; AQA's "at most" too), typed as one word,
    # list the Binomial row first. They are only inside a key word, so N, NO, AT, BA keep their Paper 1/2 commands on page 1;
    # ATLEAST keeps #46's row first and lists this one second (Nov20 Q18(a)(iii): 31), INDEPENDE Independent events first,
    # BINOMIAL Binomial Expansions first and this row second
    ('NOMORETHAN', BINOM, 'first'), ('MORE', BINOM, 'listed'), ('MORETHAN', BINOM, 'first'), ('ATMOST', BINOM, 'first'),   # crif1: our main's solve() has the key word more (inequalities), so it stays first
    ('BATCH', BINOM, 'first'), ('BATCHES', BINOM, 'first'), ('BINOMIAL', BINOM, 'second'), ('ATLEAST', BINOM, 'second'),
    ('INDEPENDE', BINOM, 'not listed'), ('N', 'nproof()  Proof: Odd, Even', 'listed'), ('N', BINOM, 'not listed'),   # crif1: our main's N page
    ('NO', 'Norm()  Vector Norm', 'listed'), ('NO', BINOM, 'not listed'), ('AT', 'statpts()  Stationary Points', 'listed'),   # crif1: our main's NO page
    ('AT', BINOM, 'not listed'), ('BA', 'Binomial Probability', 'first'), ('BA', 'Hypergeometric Probability', 'listed'),   # crif1: our main's BA page
    # Jun19 Q13(c)(i): "on each of the 5 days" lists the Independent events row first. "each" is only inside a key word, so EA
    # keeps its Paper 1/2 commands (parea() first, linmodel() still on page 1) and E expand() first; ATLEAST never lists
    # it; EVERY (Jun22 Q15's "every 100th adult": sampling), CONSECUTIV (Paper 1/2's integers, terms), DAYS never list it
    ('EACH', INDEP, 'first'), ('EAC', INDEP, 'first'), ('EA', 'parea()  Parametric Area', 'first'),
    ('EA', 'meanval()  Mean Value of f', 'listed'), ('EA', INDEP, 'not listed'), ('E', 'expand()  Expand', 'first'),   # crif1: our main's EA page (CellMean() takes the last place)
    ('ATLEAST', INDEP, 'not listed'), ('EVERY', INDEP, 'not listed'), ('CONSECUTIV', INDEP, 'not listed'), ('DAYS', INDEP, 'not listed'),
    # Nov21 Q14: the question's "two events" lists the addition rule's row third (Independent events and the Venn row keep first
    # and second, EVEN keeps nproof() second: "events" is only inside a key word); UNION under the Venn row; NEITHER, ADDITION,
    # TWOEVENTS first; OR above factor() (whose names only have "or" inside them). The label starts with Casio's cup and has no
    # "and" or "not", so the letters' and Paper 1/2 words' pages, and the other probability routes, never list it
    ('EVENTS', ORR, 'third'), ('EVENT', ORR, 'third'), ('UNION', ORR, 'second'), ('NEITHER', ORR, 'first'),
    ('ADDITION', ORR, 'first'), ('TWOEVENTS', ORR, 'first'), ('OR', ORR, 'factor()  Factorize'), ('EVEN', VSYM, ORR),
    ('P', ORR, 'not listed'), ('A', ORR, 'not listed'), ('B', ORR, 'not listed'), ('N', ORR, 'not listed'), ('NE', ORR, 'not listed'),
    ('E', ORR, 'not listed'), ('O', ORR, 'not listed'), ('U', ORR, 'not listed'), ('UN', ORR, 'not listed'), ('UNI', ORR, 'not listed'),
    ('AD', ORR, 'not listed'), ('TWO', CMP, 'first'), ('TWO', ORR, 'not listed'), ('AND', ORR, 'not listed'), ('NOT', ORR, 'not listed'),
    ('MUTUALLY', ORR, 'not listed'), ('GIVEN', ORR, 'not listed'), ('VENN', ORR, 'not listed'), ('PROBABILIT', ORR, 'not listed'),
    ('INDEPENDE', ORR, 'not listed'),
    # Nov21 Q11, Jun24 Q15(a)(b), Jun19 Q13(a): "X ~ B(n, p)" and its mean list the Binomial row: MEAN third (1-Variable and
    # Jun24 Q14(b)'s sums row first and second: checked above). rmsval() (not AQA 7357) leaves MEAN's page. ME, MEA, VAR never
    # list it (a key word is whole, or 4 letters of its start); B keeps it fourth (after Binomial Expansions and the two
    # integration forms). The VARIANCE words don't list it: a "variance" key put it on VARI, VARIA too, and on the real OS
    # (Casio's Variance() and Population Variance) VARIA's frequencies row (above) went to page 2
    ('MEAN', BINOM, 'third'), ('VARIAN', BINOM, 'not listed'), ('VARIANC', BINOM, 'not listed'), ('VARIANCES', BINOM, 'not listed'),
    ('VARI', BINOM, 'not listed'), ('ME', BINOM, 'not listed'), ('MEA', BINOM, 'not listed'), ('VAR', BINOM, 'not listed'),
    ('B', BINOM, 'fourth'),
    # Nov21 Q16 ("The discrete random variable X"), Jun23 Q15(b) ("the probability distribution"): the screen above the typed
    # dtable(). D keeps diff() and dsolve() (Paper 1/2) on page 1 (dsolvec(), 2nd-order: not AQA 7357, goes), DI diff() first;
    # TABLE, PROBABILIT keep their pages (Jun24 Q18's "1 = P(A) + P(A')"; Casio's rows on the real OS), FUNCTION its Paper 1 rows
    ('DISCRETE', DTD, 'first'), ('DISCRETE', DTD, DTABLE), ('DISC', DTD, 'first'), ('DISCRET', DTD, 'first'),
    ('DISTRIBUTION', DTD, 'third'), ('DISTRIBUTION', DTD, DTABLE), ('RANDOMVARI', DTD, 'first'),
    ('D', DIFF, 'second'), ('D', 'dsolve()  Solve dy/dx = ...', 'listed'), ('DI', DIFF, 'first'),
    ('TABLE', DTD, 'not listed'), ('PROBABILIT', DTD, 'not listed'), ('FUNCTION', DTD, 'not listed'),
    ('FUNCTION', INVERSE, 'first'),
    # Nov21 Q18(a)(i) "equal to 372", Jun23 Q14(a) "not equal to", Jun19 Q17(b)(i) "P(X not= 35)", Jun19 Q17(a), Nov21 Q18(b):
    # the row that names Normal's TOOLS items, on NORMAL's page 1 above Casio's Inverse Normal (second here; third on the real
    # OS, where NORMAL's stem "norm" finds Casio's Norm() first), second under NORMA, first under NOTEQUAL. Its label has no
    # letter first, no single letter, mu or sigma (their second bytes read as K, Q), and EQUAL finds it only inside the key
    # word, so N, NO, X, K, Q and EQUAL keep their page 1 (integrate(), cexample(), dsolve()); STANDARD (Jun22 Q11), MEAN
    # (Jun24 Q14), DISTRIBUTI (Jun23 Q15(b)) never list it
    ('NORMAL', NTL, 'Inverse Normal Cumul Dist'), ('NORMA', NTL, 'second'), ('NOTEQUAL', NTL, 'first'), ('EQUAL', NTL, 'not listed'),
    ('N', NTL, 'not listed'), ('NO', NTL, 'not listed'), ('X', NTL, 'not listed'), ('K', NTL, 'not listed'), ('Q', NTL, 'not listed'),
    ('STANDARD', NTL, 'not listed'), ('MEAN', NTL, 'not listed'), ('DISTRIBUTION', NTL, 'not listed'),
    # Nov20 Q17(a)(i) "is normally distributed": NORMALLY, the stem's word, lists the row under the Normal row (both images)
    ('NORMALLY', NTL, 'second'),
    # 4. rows that were there keep their place
    ('STATI', 'statpts()  Stationary Points', 'first'), ('COMPOS', 'compose()  Composite gf(x)', 'first'),
    # crif1: our tree's names for the tangent rows (NOV2FIX3); under NORMAL ours list Casio's Normal commands, not them
    ('TANGENT', 'Tangent to y=f(x)', 'first'), ('BINOMIAL', 'Binomial  Expansions', 'first'),
    ('NORMAL', 'NormCD(,)  Normal Cumulative Dist', 'listed'), ('TANGENT', 'Tangent: parametric curve', 'listed'),
]
# 2. (word, the row's popup lines after EXE)
POP = [
    ('PMCC', [PMCC, PMCC2, PMCC3]),                                                     # Jun23 Q10, Jun25 Q13
    ('EXCLUSIVE', [MUTEX, MUTEX2, MUTEX3]),
    ('GIVEN', [GIVEN, GIVEN2, GIVEN3]),                                                 # Jun19 Q14(a)(iii), Jun23 Q13(b)
    ('SIGNIFICANCE', [HYP, HYP2, HYP3]), ('LEVEL', [HYP, HYP2, HYP3]),                    # Jun23 Q14(b); Jun19 Q16(c)
    ('OUTLIER', [ONEVAR, ONEVAR2, ONEVAR3]),
    ('NORMAL', [NORMAL, NRM2, NRM3]),                                                   # Jun22 Q11
    ('ASSUMPTION', [BINOM, BINOM2, BINOM3]),
    ('QUOTA', [SAMP, 'Statistics, List Editor: TOOLS >', 'Sampling (the last row)']),
    ('ESTIMATE', [SUMS, SUMS2, SUMS3]), ('SUMMARISED', [SUMS, SUMS2, SUMS3]),           # Jun22 Q18(c)
    ('INDEPENDE', [INDEP, INDEP2, INDEP3]), ('BOTH', [INDEP, INDEP2, INDEP3]),          # Jun22 Q16(c), Q18(b)(iii)
    ('COMPARE', [CMP, CMP2, CMP3]), ('SPREAD', [CMP, CMP2, CMP3]), ('VARIED', [CMP, CMP2, CMP3]),   # Jun22 Q18(d)
    ('SKEWED', [BOXP, BOXP2, BOXP3]), ('SYMMETRICA', [BOXP, BOXP2, BOXP3]), ('BOX', [BOXP, BOXP2, BOXP3]),   # Jun22 Q12
    ('POPULATION', [POPN, POPN2, POPN3]), ('CENSUS', [POPN, POPN2, POPN3]), ('FRAME', [POPN, POPN2, POPN3]),   # Jun22 Q15(a)
    ('PROBABILIT', [PCNT, PCNT2, PCNT3]), ('CHOSEN', [PCNT, PCNT2, PCNT3]), ('TOTAL', [PCNT, PCNT2, PCNT3]),   # Jun22 Q16
    ('ATLEAST', [ALO, ALO2, ALO3]), ('SAMETYPE', [ALO, ALO2, ALO3]), ('SAME', [ALO, ALO2, ALO3]),            # Jun23 Q13
    ('REPLACE', [ALO, ALO2, ALO3]),
    ('VENN', [VSYM, VSYM2, VSYM3]), ('UNION', [VSYM, VSYM2, VSYM3]), ('SYMBOLS', [VSYM, VSYM2, VSYM3]),       # Jun24 Q13, Q18
    ('COMPLEMENT', [VSYM, VSYM2, VSYM3]),
    ('FREQUENCY', [FREQT, FREQT2, FREQT3]),                                                             # Jun24 Q12
    ('HISTOGRAM', [HIST1, HIST1B, HIST1C]), ('WIDTH', [HIST1, HIST1B, HIST1C]), ('GROUPED', [HIST2, HIST2B, HIST2C]),   # Jun25 Q16
    ('VARIANCE', [ONEVAR, ONEVAR2, ONEVAR3]), ('VARIANCES', [ONEVAR, ONEVAR2, ONEVAR3]),                                # Jun25 Q17(b)
    ('CORRELATION', [PMCC, PMCC2, PMCC3]), ('SCATTER', [PMCC, PMCC2, PMCC3]),                                          # Jun25 Q13
    ('INTERQUARTILE', [ONEVAR, ONEVAR2, ONEVAR3]), ('IQR', [ONEVAR, ONEVAR2, ONEVAR3]), ('QUARTILE', [ONEVAR, ONEVAR2, ONEVAR3]),  # Jun25 Q18(a)
    ('NOMORETHAN', [BINOM, BINOM2, BINOM3]), ('MORETHAN', [BINOM, BINOM2, BINOM3]), ('ATMOST', [BINOM, BINOM2, BINOM3]),            # Jun19 Q17(c)
    ('BATCH', [BINOM, BINOM2, BINOM3]),
    ('EACH', [INDEP, INDEP2, INDEP3]),                                                                                          # Jun19 Q13(c)(i)
    ('NEITHER', [ORR, ORR2, ORR3]), ('ADDITION', [ORR, ORR2, ORR3]), ('TWOEVENTS', [ORR, ORR2, ORR3]),                         # Nov21 Q14
    ('DISCRETE', [DTD, DTD2, DTD3]), ('RANDOMVARI', [DTD, DTD2, DTD3]),                                                        # Nov21 Q16
    ('NOTEQUAL', [NTL, NTL2, NTL3]),                                                                                            # Jun23 Q14(a)
]
# 3. each route, from HOME (HOME 3 = Distribution, HOME 4 = Statistics, as on the HOME screen)
ROUTES = [
    ('Hypothesis Test: Statistics, Setup tab, top row', 'HOME 4 NEXTTAB OK', ['Select Type:', 'Hypothesis Test']),
    ('1-Variable: data in List 1, Results tab, TOOLS > Comment', 'HOME 4 1 EXE 2 EXE 7 EXE NEXTTAB NEXTTAB TOOLS OK',
     ['Describe']),
    ('Normal: the label\'s Distribution (HOME 3) > Normal, its mu and sigma rows', 'HOME 3 DOWN OK', ['Normal', MU, SG]),
    ('Binomial: the label\'s Distribution (HOME 3) > Binomial > TOOLS > Conditions', 'HOME 3 OK TOOLS', ['Conditions']),
    ('Sampling: Statistics, List Editor, TOOLS, the last row', 'HOME 4 TOOLS UP', ['Sampling']),
    ('Discrete (Table): the label\'s Distribution (HOME 3), its 9th row, columns x and P(X=x)', 'HOME 3' + ' DOWN' * 8 + ' OK',
     ['Discrete (Table)', 'P(X=x)', 'Find:']),
]

with ThreadPoolExecutor(16) as ex:
    words = sorted({w for w, _, _ in LIST} | {w for w, _ in POP})
    lists = dict(zip(words, ex.map(lambda w: rows(run(SEARCH(w))), words)))
    pops = list(ex.map(lambda p: said(run(SEARCH(p[0]) + ' EXE')), POP))
    routes = list(ex.map(lambda r: said(run(r[1])), ROUTES))
    off = said(run(SEARCH('NORMAL'), True))
    off2 = said(run(SEARCH('BOTH') + ' EXE', True))
    off3 = said(run(SEARCH('COMPARE') + ' EXE', True))
    # Jun22 Q11: STANDARD lists 1-Variable first; the student goes down to the Normal row by its text; and the keys as
    # played (critique-jun22-B): one DOWN, from HOME, for STANDARD and DEVIATION (the question's words)
    STD = ' '.join(LETTER[c] for c in 'STANDARD')
    home_rows = rows(run('HOME CATALOG ' + STD))
    down = lambda r: ' DOWN' * (r.index(NORMAL) if NORMAL in r else 0)
    std = said(run(SEARCH('STANDARD') + down(lists['STANDARD']) + ' EXE'))
    std_home = said(run('HOME CATALOG ' + STD + down(home_rows) + ' EXE'))
    off4 = said(run(SEARCH('STANDARD') + ' DOWN EXE', True))
    std_down = said(run('HOME CATALOG ' + STD + ' DOWN EXE'))
    dev_down = said(run('HOME CATALOG ' + ' '.join(LETTER[c] for c in 'DEVIATION') + ' DOWN EXE'))
    # Jun22 Q12: the novice's keys, HOME CATALOG SKEWED (the row is the only one), EXE
    skew_home = said(run('HOME CATALOG ' + ' '.join(LETTER[c] for c in 'SKEWED') + ' EXE'))
    off5 = said(run(SEARCH('SKEWED') + ' EXE', True))
    # Jun22 Q15(a): the novice's keys, HOME CATALOG POPULATION, EXE
    pop_home = said(run('HOME CATALOG ' + ' '.join(LETTER[c] for c in 'POPULATION') + ' EXE'))
    off6 = said(run(SEARCH('POPULATION') + ' EXE', True))
    # Jun22 Q16: the novice's keys, HOME CATALOG PROBABILIT (from "Find the probability"), EXE
    prob_home = said(run('HOME CATALOG ' + ' '.join(LETTER[c] for c in 'PROBABILIT') + ' EXE'))
    off7 = said(run(SEARCH('PROBABILIT') + ' EXE', True))
    # Jun23 Q13: the novice's keys, HOME CATALOG ATLEAST / SAME, EXE; LEAST lists leastn() first, so DOWN to the row by its text
    alo_home = said(run('HOME CATALOG ' + ' '.join(LETTER[c] for c in 'ATLEAST') + ' EXE'))
    same_home = said(run('HOME CATALOG ' + ' '.join(LETTER[c] for c in 'SAME') + ' EXE'))
    least = said(run(SEARCH('LEAST') + ' DOWN' * (lists['LEAST'].index(ALO) if ALO in lists['LEAST'] else 0) + ' EXE'))
    off8 = said(run(SEARCH('ATLEAST') + ' EXE', True))
    # Jun24: the novice's keys, HOME CATALOG VENN (Q13's "Venn diagrams") EXE, and PROBABILIT / EVENT (Q18's "table of
    # probabilities", "Event G") then DOWN to the row by its text; Paper 1/2's words and the area words, for "not listed"
    to_row = lambda r: ' DOWN' * (r.index(VSYM) if VSYM in r else 0)
    venn_home = said(run('HOME CATALOG ' + ' '.join(LETTER[c] for c in 'VENN') + ' EXE'))
    PRB, EVT = (' '.join(LETTER[c] for c in w) for w in ('PROBABILIT', 'EVENT'))
    prob_rows, event_rows = rows(run('HOME CATALOG ' + PRB)), rows(run('HOME CATALOG ' + EVT))
    vprob_home = said(run('HOME CATALOG ' + PRB + to_row(prob_rows) + ' EXE'))
    vevent_home = said(run('HOME CATALOG ' + EVT + to_row(event_rows) + ' EXE'))
    vprob = said(run(SEARCH('PROBABILIT') + to_row(lists['PROBABILIT']) + ' EXE'))
    pure = {w: rows(run(SEARCH(w))) for w in ('INTERSECTI', 'INTERSECT', 'NOT', 'NOTATION', 'SET', 'SETS', 'REGION', 'SHADED', 'DIAGRAM', 'ONE')}
    off9 = said(run(SEARCH('VENN') + ' EXE', True))
    # Jun24 Q14: the novice's keys, HOME CATALOG MEAN ("Calculate the mean"), DOWN to the sums row by its text, EXE
    MN = ' '.join(LETTER[c] for c in 'MEAN')
    mean_rows = rows(run('HOME CATALOG ' + MN))
    sums_home = said(run('HOME CATALOG ' + MN + ' DOWN' * (mean_rows.index(SUMS) if SUMS in mean_rows else 0) + ' EXE'))
    mean_down = said(run('HOME CATALOG ' + MN + ' DOWN EXE'))     # the keys as replayed (replay-m1-b: MEAN DOWN EXE)
    # Jun24 Q12: the novice's keys, HOME CATALOG INTERQUART (the question's word), DOWN to the frequency row by its text, EXE
    IQ = ' '.join(LETTER[c] for c in 'INTERQUART')
    iq_rows = rows(run('HOME CATALOG ' + IQ))
    freq_home = said(run('HOME CATALOG ' + IQ + ' DOWN' * (iq_rows.index(FREQT) if FREQT in iq_rows else 0) + ' EXE'))
    off10 = said(run(SEARCH('FREQUENCY') + ' EXE', True))
    # Jun24 Q18: the novice's keys, HOME CATALOG PROBABILIT ("table of probabilities"), DOWN to the row by its text, EXE;
    # TABLE from Calculate the same; PROBABILIT PGDOWN for leastn()
    to_tot = lambda r: ' DOWN' * (r.index(TOT1) if TOT1 in r else 0)
    tot_home = said(run('HOME CATALOG ' + PRB + to_tot(prob_rows) + ' EXE'))
    tot_table = said(run(SEARCH('TABLE') + to_tot(lists['TABLE']) + ' EXE'))
    prob_pg2 = rows(run(SEARCH('PROBABILIT') + ' PGDOWN'))
    off11 = said(run(SEARCH('PROBABILIT') + ' DOWN DOWN EXE', True))
    # Jun25 Q16: the novice's keys, HOME CATALOG HISTOGRAM (the question's word), EXE; DOWN to the second row by its text, EXE
    HG = ' '.join(LETTER[c] for c in 'HISTOGRAM')
    hist_rows = rows(run('HOME CATALOG ' + HG))
    hist1_home = said(run('HOME CATALOG ' + HG + ' EXE'))
    hist2_home = said(run('HOME CATALOG ' + HG + ' DOWN' * (hist_rows.index(HIST2) if HIST2 in hist_rows else 0) + ' EXE'))
    hist2 = said(run(SEARCH('HISTOGRAM') + ' DOWN EXE'))
    off12 = said(run(SEARCH('HISTOGRAM') + ' EXE', True))
    off13 = said(run(SEARCH('HISTOGRAM') + ' DOWN EXE', True))
    # Jun25 Q17(b): the novice's keys, HOME CATALOG VARIANCE (the question's word), EXE; then what the lines say, from HOME:
    # Statistics (HOME 4), the eight values typed into List 1, the Results tab, TOOLS > Comment (> Describe)
    VR = ' '.join(LETTER[c] for c in 'VARIANCE')
    var_rows = rows(run('HOME CATALOG ' + VR))
    var_home = said(run('HOME CATALOG ' + VR + ' EXE'))
    off14 = said(run(SEARCH('VARIANCE') + ' EXE', True))
    Q17 = [2, 4, 3, 1, 4, 5, 2, 3]
    Q17K = 'HOME 4 ' + ' '.join(' '.join(str(x)) + ' EXE' for x in Q17) + ' NEXTTAB NEXTTAB'
    q17_res = run(Q17K)
    q17_com = said(run(Q17K + ' TOOLS OK OK'))
    # Jun25 Q13: the novice's keys, HOME CATALOG SCATTER (the question's "scatter diagrams") and CORRELATIO EXE
    sc_home = said(run('HOME CATALOG ' + ' '.join(LETTER[c] for c in 'SCATTER') + ' EXE'))
    co_home = said(run('HOME CATALOG ' + ' '.join(LETTER[c] for c in 'CORRELATIO') + ' EXE'))
    off15 = said(run(SEARCH('SCATTER') + ' EXE', True))
    # Jun25 Q18(a): the novice's keys, HOME CATALOG INTERQUART (the question's "interquartile range"; the 1-Variable row is
    # first) EXE; then the quartiles from Normal's Find form (HOME 3 > Normal, TOOLS > Find x, P, mu or sigma), from HOME
    iqr_home = said(run('HOME CATALOG ' + IQ + ' EXE'))
    off16 = said(run(SEARCH('INTERQUARTILE') + ' EXE', True))
    Q18K = 'HOME 3 DOWN OK TOOLS DOWN OK DOWN 0 DOT %s EXE DOWN 5 DOT 7 EXE 1 DOT 2 EXE NEXTTAB'
    q18lo, q18hi = run(Q18K % '2 5'), run(Q18K % '7 5')
    # Jun25 Q19: the novice's keys, HOME CATALOG MUTUALLY ("mutually exclusive"), GIVEN (Y' | Z': the Venn row's "|"),
    # INDEPENDE ("not independent") EXE; PROBABILIT EXE and DOWN to "1 = P(A) + P(A')" EXE are prob_home and tot_home
    mutex_home, given_home, indep_home = (said(run('HOME CATALOG ' + ' '.join(LETTER[c] for c in w) + ' EXE'))
                                          for w in ('MUTUALLY', 'GIVEN', 'INDEPENDE'))
    # Jun19 Q17(c): the novice's keys, HOME CATALOG NOMORETHAN ("no more than 3") and BATCH ("batches of 13") EXE; BINOMIAL
    # DOWN EXE (the row second). Then from HOME what the lines say: (b)(ii)'s p from Normal (HOME 3 > Normal), (X<=) 35, with
    # (a)'s mu and sigma typed as that form shows them (10 figures); Distribution > Binomial (HOME 3, the first row) with
    # line 1's x out of n and that p; its result; line 1's TOOLS > Conditions
    nmt_home, batch_home = (said(run('HOME CATALOG ' + ' '.join(LETTER[c] for c in w) + ' EXE')) for w in ('NOMORETHAN', 'BATCH'))
    binom_down = said(run(SEARCH('BINOMIAL') + ' DOWN EXE'))
    off17 = said(run(SEARCH('NOMORETHAN') + ' EXE', True))
    bw_z = statistics.NormalDist()
    bw_za, bw_zb = bw_z.inv_cdf(0.1), bw_z.inv_cdf(1 - 0.8)        # P(X < 30) = 0.1; P(X > 32.5) = 0.8, so P(X < 32.5) = 0.2
    bw_sg = (32.5 - 30) / (bw_zb - bw_za)
    bw_mu = 30 - bw_za * bw_sg
    bw_keys = lambda v: ' '.join('DOT' if c == '.' else c for c in v)
    bw_flat = lambda d: [''.join(t for x, yy, t in sorted(d) if yy == y) for y in sorted({y for x, y, t in d})]
    bw_qb = bw_flat(run('HOME 3 DOWN OK DOWN DOWN DOWN 3 5 EXE %s EXE %s EXE NEXTTAB' % (bw_keys('%.10g' % bw_mu), bw_keys('%.10g' % bw_sg))))
    bw_p = next((m.group(1) for m in (re.fullmatch(r'P\(X\x1035\)=(0\.\d+)', l) for l in bw_qb) if m), '')
    bw_m = next((m for m in (re.match(r'(\w) out of (\w)\. ', l) for l in nmt_home) if m), None)
    # the question's numbers on the line's letters: no more than 3 brownies (x) out of a batch of 13 (n)
    bw_fill = {'x': '3', 'n': '13'} if bw_m and bw_m.groups() == ('x', 'n') else {}
    bw_form = said(run('HOME 3 OK'))
    BWK = 'HOME 3 OK DOWN DOWN %s EXE %s EXE %s EXE' % (bw_keys(bw_fill.get('x', '0')), bw_keys(bw_fill.get('n', '0')), bw_keys(bw_p or '0'))
    bw_res = bw_flat(run(BWK + ' NEXTTAB'))
    bw_cond = bw_flat(run(BWK + ' TOOLS DOWN OK'))
    # Jun19 Q13(c)(i): the novice's keys, HOME CATALOG EACH ("on each of the 5 days") EXE. Then from HOME: (b)(ii)'s P(X>=5),
    # Distribution > Binomial (HOME 3, the first row), Tail (X>=) by its text ("at least 5"), x 5, Numtrial 30, p 0.2; line
    # 1's product typed in Calculate (HOME OK), one factor a day
    each_home = said(run('HOME CATALOG ' + ' '.join(LETTER[c] for c in 'EACH') + ' EXE'))
    off18 = said(run(SEARCH('EACH') + ' EXE', True))
    # Jun19 Q14: the novice's keys, HOME CATALOG PROBABILIT ("Find the probability"), GIVEN ("given that"), MUTUALLY ("mutually
    # exclusive") EXE are prob_home, given_home and mutex_home
    off19 = said(run(SEARCH('MUTUALLY') + ' EXE', True))
    sk_tails = [t for x, y, t in sorted(run('HOME 3 OK OK'), key=lambda r: r[1]) if y >= 60 and t.startswith('(') and t.endswith(')')]
    sk_tail = str(sk_tails.index('(X\x12)') + 1) if '(X\x12)' in sk_tails else '0'
    sk_res = bw_flat(run('HOME 3 OK OK %s DOWN DOWN 5 EXE 3 0 EXE 0 DOT 2 EXE NEXTTAB' % sk_tail))
    sk_p = next((m.group(1) for m in (re.fullmatch(r'P\(X\x125\)=(0\.\d+)', l) for l in sk_res) if m), '')
    sk_rule = next((l for l in each_home if l.startswith('P(A and B) = ')), '')
    sk_days = int(re.search(r'on each of the (\d+) days', 'Calculate the probability that he will fall off his skateboard at'
                            ' least 5 times on each of the 5 days.').group(1))
    # "P(A and B) = P(A) x P(B), and so on": one event a day, A, B, C, D, E, each with P = (b)(ii)'s p
    sk_expr = (' %s ' % TIMES).join('P(%s)' % c for c in 'ABCDEFGHIJ'[:sk_days]) if sk_rule.endswith(SOON) else ''
    sk_typed = sk_expr
    for c in 'ABCDEFGHIJ': sk_typed = sk_typed.replace('P(%s)' % c, sk_p or '0')
    sk_got = [t for x, y, t in run('HOME OK ' + ' '.join('MUL' if ch == TIMES else bw_keys(ch) for ch in sk_typed.replace(' ', ''))
                                   + ' EXE', maths=True) if re.fullmatch(r'\d+(\.\d+)?', t)] if sk_typed else []
    # Jun19 Q16(c): the novice's keys, HOME CATALOG LEVEL and SIGNIFICAN (the question's "10% significance level") EXE. Then
    # from HOME what the lines say: Statistics (HOME 4), the Setup tab, its top row, line 2's test by its text; a 1-Sample Z
    # Test with (b)'s numbers (Data: Variable, mu not= mu0) and the question's 10% as Level, on the Level row found by its text
    # (after n it is one row down on this build, none with #4's order); the Results tab, its TOOLS, the place line 2 names
    # by its text, PGDOWN to the significance level
    lv_home, sig_home = (said(run('HOME CATALOG ' + ' '.join(LETTER[c] for c in w) + ' EXE')) for w in ('LEVEL', 'SIGNIFICAN'))
    off20 = said(run(SEARCH('LEVEL') + ' EXE', True))
    lv_l2 = next((l for l in lv_home if '; level: ' in l), '')
    lv_test, lv_place = lv_l2.split('; level: ') if lv_l2 else ('', '')
    lv_q = 'At the 10% significance level, the null hypothesis is rejected.'
    lv_pc = int(re.search(r'At the (\d+)% significance level', lv_q).group(1))
    lv_lvl = Fraction(lv_pc, 100)
    lv_types = [t for x, y, t in sorted(run('HOME 4 NEXTTAB OK'), key=lambda r: r[1]) if x == 85 and y >= 72]
    LVS = 'HOME 4 NEXTTAB OK' + ' DOWN' * (lv_types.index(lv_test) if lv_test in lv_types else 0) + ' OK'
    LVF = LVS + ' DOWN DOWN OK 2 DOWN OK 1 DOWN 7 8 DOT 9 EXE 2 5 EXE 8 0 DOT 4 EXE 9 1 8 EXE'
    lv_type = ' '.join('DOT' if c == '.' else c for c in '%g' % float(lv_lvl))
    lv_forms = [(k, bw_flat(run(LVF + ' DOWN' * k + ' %s EXE' % lv_type))) for k in range(3)]
    lv_k = next((k for k, f in lv_forms if 'Level:%g' % float(lv_lvl) in f), 0)
    LVK = LVF + ' DOWN' * lv_k + ' %s EXE' % lv_type
    lv_res = bw_flat(run(LVK + ' NEXTTAB'))
    lv_set_tools = [t for x, y, t in sorted(run(LVS + ' TOOLS'), key=lambda r: r[1]) if x == 67 and y >= 72]
    lv_tools = [t for x, y, t in sorted(run(LVK + ' NEXTTAB TOOLS'), key=lambda r: r[1]) if x == 67 and y >= 72]
    lv_ass = bw_flat(run(LVK + ' NEXTTAB TOOLS' + ' DOWN' * (lv_tools.index('Assumptions') if 'Assumptions' in lv_tools else 0) + ' OK PGDOWN'))
    # (c) itself has no numbers: the default form run ("No data"); the place line 2 names on the Setup tab's TOOLS, by its
    # text; its row for the question's "mean" (a row whose first word is a word of the question), by its text
    lv_nodata = said(run(LVS + ' NEXTTAB'))
    lv_q0 = 'Another test is performed to determine whether the mean amount of fat purchased per person has changed'
    LVW = LVS + ' TOOLS' + ' DOWN' * (lv_set_tools.index(lv_place) if lv_place in lv_set_tools else 0) + ' OK'
    lv_wrows = [t for x, y, t in sorted(run(LVW), key=lambda r: r[1]) if x == 67 and y >= 72]
    lv_wk = next((k for k, t in enumerate(lv_wrows) if t.split()[0].lower() in lv_q0.lower().split()), -1)
    lv_wt = bw_flat(run(LVW + ' DOWN' * max(lv_wk, 0) + ' OK'))
    # Jun19 Q10: the novice's keys, HOME CATALOG CORRELATIO (the question's "correlation") and EXE (co_home above); the
    # options' words STRONG and MODERATE. Then a cross-check from HOME: the crosses typed in Statistics (List 1 x, List 2 y),
    # Setup tab's calculation 2-Variable, Results tab, TOOLS > Comment > Correlation
    q10_rows = rows(run('HOME CATALOG ' + ' '.join(LETTER[c] for c in 'CORRELATIO')))
    q10_opt = {w: said(run('HOME CATALOG ' + ' '.join(LETTER[c] for c in w))) for w in ('STRONG', 'MODERATE')}
    off21 = said(run(SEARCH('CORRELATION') + ' EXE', True))
    Q10X = [(284, 421), (387, 465), (448, 476), (500, 506), (552, 540), (595, 547), (622, 556)]   # page 12, axes x=197, y=681
    q10_pts = [(x - 197, 681 - y) for x, y in Q10X]
    q10_typed = lambda vs: ' '.join(' '.join(str(v)) + ' EXE' for v in vs)
    q10_com = bw_flat(run('HOME 4 RIGHT LEFT %s RIGHT %s LEFT%s NEXTTAB PGUP PGUP OK 1 DOWN OK 2 NEXTTAB TOOLS 1 2'
                          % (q10_typed(x for x, y in q10_pts), q10_typed(y for x, y in q10_pts), ' UP' * len(q10_pts))))
    # Nov21 Q14: the novice's keys, HOME CATALOG EVENTS (the question's "two events"), DOWN to the Venn row and to the addition
    # rule's row by their text, EXE; UNION (the Venn row's key) the same; INDEPENDE ((c)'s "independent events") and GIVEN
    # ((b)'s "|", "given" in the Venn row) EXE are indep_home and given_home. The Equation menu (HOME 2) read for its Solver row
    EVS, UNS = (' '.join(LETTER[c] for c in w) for w in ('EVENTS', 'UNION'))
    q14_ev, q14_un = rows(run('HOME CATALOG ' + EVS)), rows(run('HOME CATALOG ' + UNS))
    to_orr = lambda r: ' DOWN' * (r.index(ORR) if ORR in r else 0)
    q14_venn = said(run('HOME CATALOG ' + EVS + to_row(q14_ev) + ' EXE'))
    q14_home = said(run('HOME CATALOG ' + EVS + to_orr(q14_ev) + ' EXE'))
    q14_union = said(run('HOME CATALOG ' + UNS + to_orr(q14_un) + ' EXE'))
    off22 = said(run(SEARCH('NEITHER') + ' EXE', True))
    q14_eqmenu = [t for x, y, t in sorted(run('HOME 2'), key=lambda r: r[1]) if x == 18 and y >= 60]
    # Nov21 Q11: the novice's keys (critique-nov21-B: B, then MEAN), HOME CATALOG B (the question's B(n, p)) and MEAN (one of
    # its only words), DOWN to the Binomial row by its text, EXE. Then what line 1 says, from HOME: Distribution (HOME 3),
    # Binomial (its first row), TOOLS, Conditions by its text, OK, PGDOWN to the numbers; with the form's defaults (n and p
    # are what the question asks for), and with n = 625, p = 0.36 typed (the answer checked on the screen)
    to_bin = lambda r: ' DOWN' * (r.index(BINOM) if BINOM in r else 0)
    q11_mr, q11_br = rows(run('HOME CATALOG ' + MN)), rows(run('HOME CATALOG ' + LETTER['B']))
    q11_mean, q11_b = said(run('HOME CATALOG ' + MN + to_bin(q11_mr) + ' EXE')), said(run('HOME CATALOG ' + LETTER['B'] + to_bin(q11_br) + ' EXE'))
    off23 = said(run(SEARCH('MEAN') + ' DOWN DOWN EXE', True))
    q11_dist = [t for x, y, t in sorted(run('HOME 3'), key=lambda r: r[1]) if x == 18 and y >= 60]
    q11_tools = [t for x, y, t in sorted(run('HOME 3 OK TOOLS'), key=lambda r: r[1]) if x == 67 and y >= 72]
    Q11C = 'HOME 3' + ' DOWN' * (q11_dist.index('Binomial') if 'Binomial' in q11_dist else 0) + ' OK%s TOOLS' \
           + ' DOWN' * (q11_tools.index('Conditions') if 'Conditions' in q11_tools else 0) + ' OK PGDOWN'
    q11_cond = bw_flat(run(Q11C % ''))
    q11_chk = bw_flat(run(Q11C % ' DOWN DOWN DOWN 6 2 5 EXE 0 DOT 3 6 EXE'))
    # Nov21 Q16: the novice's keys, HOME CATALOG DISCRETE (the stem's first word) EXE; Jun23 Q15(b): HOME CATALOG DISTRIBUTI
    # ("the probability distribution"), DOWN to the row by its text, EXE. Then what the lines say, from HOME: Distribution
    # (HOME 3), DOWN to the row line 1 numbers, OK; each question's x and P(X=x) typed into the two columns (letters with
    # ALPHA: C on SQRT, K on LPAR); Nov21: Find left as P(From<=X<=To), From 3 and To empty for P(X>=3) (the empty end is no
    # end), NEXTTAB; Jun23: Find's shape picked by its text (P(From<=X<To) for P(1<=N<5)), From 1, To 5, NEXTTAB, FORMAT
    DSC, DSB = (' '.join(LETTER[c] for c in w) for w in ('DISCRETE', 'DISTRIBUTI'))
    q16_rows, q15_rows = rows(run('HOME CATALOG ' + DSC)), rows(run('HOME CATALOG ' + DSB))
    q16_home = said(run('HOME CATALOG ' + DSC + ' EXE'))
    q15_home = said(run('HOME CATALOG ' + DSB + ' DOWN' * (q15_rows.index(DTD) if DTD in q15_rows else 0) + ' EXE'))
    off24 = said(run(SEARCH('DISCRETE') + ' EXE', True))
    dt_m = next((m for m in (re.fullmatch(r'Its (\d+)th row, (.+):', l) for l in q16_home) if m), None)
    dt_row, dt_name = (int(dt_m.group(1)), dt_m.group(2)) if dt_m else (1, '')
    DTK = 'HOME 3' + ' DOWN' * (dt_row - 1) + ' OK'
    dt_screen = run(DTK)
    dt_key = lambda v: ' '.join('DOT' if ch == '.' else 'ALPHA ' + LETTER[ch.upper()] if ch.isalpha() else ch for ch in v)
    dt_typed = lambda tab: ' '.join('%s EXE %s EXE' % (dt_key(str(x)), dt_key(p)) for x, p in tab)
    # Nov21 Q16's function, worked out here: P(X=x) = c(7 - 2x) for x = 0..3 (7c, 5c, 3c, c), k for x = 4
    q16_tab = [(x, ('%dc' % (7 - 2 * x)).replace('1c', 'c')) for x in range(4)] + [(4, 'k')]
    q16_res = run(DTK + ' ' + dt_typed(q16_tab) + ' DOWN DOWN 3 EXE DOWN NEXTTAB', maths=True)
    q16_work = said(run(DTK + ' ' + dt_typed(q16_tab) + ' DOWN DOWN 3 EXE DOWN NEXTTAB TOOLS EXE'))
    # Jun23 Q15(b)'s table as printed (n = 0..5, "6 or more" typed as 6)
    q15_tab = [(0, '0.14'), (1, '0.37'), (2, '0.9k'), (3, '0.25'), (4, '0.4k'), (5, '1.7k'), (6, '0')]
    q15_shapes = [t for x, y, t in sorted(run(DTK + ' ' + dt_typed(q15_tab) + ' DOWN OK'), key=lambda r: r[1]) if x == 67 and y >= 72]
    q15_pick = q15_shapes.index('P(From\x10X<To)') + 1 if 'P(From\x10X<To)' in q15_shapes else 0
    q15_res = bw_flat(run(DTK + ' ' + dt_typed(q15_tab) + ' DOWN OK %d DOWN 1 EXE 5 EXE NEXTTAB FORMAT' % q15_pick, maths=True))
    # Nov21 Q18(a)(i), Jun19 Q17(b)(i): the novice's keys, HOME CATALOG NORMAL (the stems' "normal"), DOWN to the row by its
    # text, EXE; Jun23 Q14(a): HOME CATALOG NOTEQUAL (its "not equal", one word) EXE. Then the items the lines name, from HOME:
    # Distribution (HOME 3), the label's Normal by its text, TOOLS, each item by its text: Conditions with Nov21's 372 and
    # 3.5 (PGDOWN to its last line); Find mu and sigma with Jun19 Q17(a)'s two values (the second P's "greater than" picked
    # by its text) and with Nov21 Q18(b)(ii)'s; Find x, P, mu or sigma with Nov21 Q18(b)(i)'s
    NRM, NEQ = (' '.join(LETTER[c] for c in w) for w in ('NORMAL', 'NOTEQUAL'))
    ntl_rows = rows(run('HOME CATALOG ' + NRM))
    ntl_home = said(run('HOME CATALOG ' + NRM + ' DOWN' * (ntl_rows.index(NTL) if NTL in ntl_rows else 0) + ' EXE'))
    neq_home = said(run('HOME CATALOG ' + NEQ + ' EXE'))
    # Nov20 Q17(a)(i): the novice's keys, HOME CATALOG NORMALLY (the stem's "is normally distributed") DOWN EXE
    NLY = ' '.join(LETTER[c] for c in 'NORMALLY')
    nly_rows = rows(run('HOME CATALOG ' + NLY))
    nly_home = said(run('HOME CATALOG ' + NLY + ' DOWN EXE'))
    off25 = said(run(SEARCH('NOTEQUAL') + ' EXE', True))
    nt_app = NTL.split(': ', 1)[1].split()[0] if ': ' in NTL else ''
    nt_dist = [t for x, y, t in sorted(run('HOME 3'), key=lambda r: r[1]) if x == 18 and y >= 60]
    NTA = 'HOME 3' + ' DOWN' * (nt_dist.index(nt_app) if nt_app in nt_dist else 0) + ' OK'
    nt_tools = [t for x, y, t in sorted(run(NTA + ' TOOLS'), key=lambda r: r[1]) if x == 67 and y >= 72]
    nt_items = [NTL2.split(': ', 1)[0]] + NTL3.split('; ')
    nt_key = lambda item, typed: NTA + typed + ' TOOLS' + ' DOWN' * (nt_tools.index(item) if item in nt_tools else 0) + ' OK'
    nt_cond = bw_flat(run(nt_key(nt_items[0], ' DOWN DOWN DOWN DOWN 3 7 2 EXE 3 DOT 5 EXE')))
    nt_cond2 = bw_flat(run(nt_key(nt_items[0], ' DOWN DOWN DOWN DOWN 3 7 2 EXE 3 DOT 5 EXE') + ' PGDOWN'))
    NT2 = nt_key(nt_items[1], '') + ' 3 0 EXE 0 DOT 1 EXE DOWN 3 2 DOT 5 EXE OK'
    nt_gt = [t for x, y, t in sorted(run(NT2), key=lambda r: r[1]) if x == 67 and y >= 72]
    nt_gtk = next((i + 1 for i, t in enumerate(nt_gt) if ': greater than' in t), 0)      # "greater than, exceeds"
    nt_q17 = bw_flat(run(NT2 + ' %d 0 DOT 8 EXE NEXTTAB' % nt_gtk))
    nt_q18b = bw_flat(run(nt_key(nt_items[1], '') + ' 3 4 6 EXE 0 DOT 9 7 5 EXE DOWN 3 3 6 EXE 0 DOT 1 4 EXE NEXTTAB'))
    nt_q18a = bw_flat(run(nt_key(nt_items[2], '') + ' 3 4 6 EXE 0 DOT 9 7 5 EXE NEXTTAB'))

for w, row, how in LIST:
    r = lists[w]
    if how == 'first': ok = r[:1] == [row]
    elif how == 'second': ok = r[1:2] == [row]
    elif how == 'third': ok = r[2:3] == [row]
    elif how == 'fourth': ok = r[3:4] == [row]
    elif how == 'listed': ok = row in r
    elif how == 'not listed': ok = row not in r
    else: ok = row in r and (how not in r or r.index(row) < r.index(how))
    check('search %s: %s %s' % (w[:10], row, how if how in ('first', 'second', 'third', 'fourth', 'listed', 'not listed') else 'above ' + how), ok, '-> %r' % r)
for (w, want), got in zip(POP, pops):
    check('search %s EXE: %s' % (w[:10], want[1]), all(l in got for l in want), '-> %r' % got)
for (name, keys, want), got in zip(ROUTES, routes):
    check('route ' + name, all(any(l in t for t in got) for l in want), '-> %r' % got)
check('+ off: SHIFT CATALOG is not search, no rows', not any(n in t for t in off for n in (NORMAL, HYP, PMCC, 'Search')), '-> %r' % off)
check('+ off: BOTH EXE draws no row or line', not any(n in t for t in off2 for n in (INDEP, INDEP2, INDEP3, 'Search')), '-> %r' % off2)
check('+ off: COMPARE EXE draws no row or line', not any(n in t for t in off3 for n in (CMP, CMP2, CMP3, 'Search')), '-> %r' % off3)

# 5. Q10: the options; the bounds read from the screen's line; only -6/5 (the mark scheme's answer) falls outside
q10 = [Fraction(-6, 5), Fraction(-3, 5), Fraction(0), Fraction(1)]
m = re.search(r'r is (-?\d+) to (-?\d+) only', ' '.join(pops[0]))
lo, hi = (int(m.group(1)), int(m.group(2))) if m else (0, 0)
check('Q10: the screen\'s rule leaves only -6/5 impossible', [v for v in q10 if not lo <= v <= hi] == [Fraction(-6, 5)],
      'bounds %r' % ((lo, hi),))
# Q11: every pair of mutually exclusive events on six equally likely outcomes; which statements always hold
S = range(6)
subsets = [set(c) for n in range(1, 6) for c in combinations(S, n)]
P = lambda E: Fraction(len(E), 6)
pairs = [(A, B) for A in subsets for B in subsets if not A & B]
tick = {'P(AuB)=P(A)xP(B)': all(P(A | B) == P(A) * P(B) for A, B in pairs),
        'P(AuB)=P(A)-P(B)': all(P(A | B) == P(A) - P(B) for A, B in pairs),
        'P(AnB)=0': all(P(A & B) == 0 for A, B in pairs), 'P(AnB)=1': all(P(A & B) == 1 for A, B in pairs)}
check('Q11: of the four statements only P(AnB)=0 always holds, and the screen says it (n = and)',
      [k for k in tick if tick[k]] == ['P(AnB)=0'] and any(l.split(': ')[0] == 'P(A and B) = 0' for l in pops[1]), repr(tick))
check('Q11: P(A or B) = P(A) + P(B) for every mutually exclusive pair',
      all(P(A | B) == P(A) + P(B) for A, B in pairs) and 'P(A or B) = P(A) + P(B)' in pops[1])
# conditional: counting outcomes of A inside B gives P(A and B)/P(B), for every pair of events
check('given: P(A given B) by counting = P(A and B) / P(B)',
      all(Fraction(len(A & B), len(B)) == P(A & B) / P(B) for A in subsets for B in subsets))
# line 2 as the student reads it (#132): "= <top> / <bottom>", each the number of what it names (people, picks) among equally
# likely ones; A and B are sets of them. From HOME (GIVEN EXE)
giv_parts = lambda got: next((l[2:].split(' %s ' % DIV, 1) for l in got if l.startswith('= ') and (' %s ' % DIV) in l), ['', ''])
PART2 = {'A that are also B': lambda A, B: A & B, 'everyone in B': lambda A, B: B}
def line2(parts, A, B):
    if parts[0] not in PART2 or parts[1] not in PART2 or not PART2[parts[1]](A, B): return None
    return Fraction(len(PART2[parts[0]](A, B)), len(PART2[parts[1]](A, B)))
giv2 = giv_parts(given_home)
check('given: line 2 "%s" from HOME is line 1, P(A and B) %s P(B), for every pair of events on six outcomes, and A inside B'
      ' gives P(A) %s P(B)' % (GIVEN3, DIV, DIV),
      GIVEN3 in given_home and all(line2(giv2, A, B) == P(A & B) / P(B) for A in subsets for B in subsets)
      and all(line2(giv2, A, B) == P(A) / P(B) for A in subsets for B in subsets if A <= B), '-> %r' % given_home)

# 6. Jun22 Q18(c): the formulas as the screen says them after ESTIMATE EXE ('name = form or form', parts split by ',  ')
def forms(got):
    form = {}
    for l in got:
        for part in l.split(',  '):
            if ' = ' in part: form[part.split(' = ')[0]] = part.split(' = ', 1)[1].split(' or ')
    return form
form = forms(pops[[w for w, _ in POP].index('ESTIMATE')])
calc = lambda e: eval(e.replace(DIV, '/').replace(ROOT, 'math.sqrt'), {'math': math, 'Fraction': Fraction})
# what the student writes: the question's sum h = 69.2 for sum x, its sum (h - h-bar)^2 = 2.81 for Sxx, its 40 for n
put = lambda e: re.sub(r'\bn\b', '40', e.replace(SUMG + 'x', '69.2').replace('Sxx', '2.81'))
mean, sd = put(form.get(XB, [''])[0]), put(form.get(SG, [''])[0])
check('Q18(c) B1: mean = 69.2 %s 40 = 1.73' % DIV, mean == '69.2 %s 40' % DIV and
      calc(mean.replace('69.2', 'Fraction("69.2")')) == Fraction('1.73'), '-> %r' % mean)
check('Q18(c) M1: %s = %s(2.81 %s 40), the mark scheme\'s typical solution' % (SG, ROOT, DIV), sd == '%s(2.81 %s 40)' % (ROOT, DIV) and
      abs(calc(sd) - math.sqrt(2.81 / 40)) < 1e-12, '-> %r' % sd)
check('Q18(c) A1: %s = 0.265, in the mark scheme\'s [0.265, 0.27] (its other form, %s(2.81 %s 39) = 0.268, is too)' % (SG, ROOT, DIV),
      sd and 0.265 <= calc(sd) <= 0.27 and round(calc(sd), 3) == 0.265 and 0.265 <= math.sqrt(2.81 / 39) <= 0.27, '-> %r' % sd)
check('Q18(c): the first Sxx form is the question\'s sum (h - h-bar)^2 written with x',
      form.get('Sxx', [''])[0] == '%s(x-%s)%s' % (SUMG, XB, SQ2), '-> %r' % form.get('Sxx'))
# on data: sum binds the term after it with its square (sum (x - x-bar)^2 = the sum of the squares)
def over(e, d, xb=None, sxx=None):
    e = e.replace(SQ2, '**2').replace(SUMG, 'S_').replace(XB, 'xb').replace(DIV, '/').replace(ROOT, 'math.sqrt')
    e = re.sub(r'S_(\([^()]*\)|x)((?:\*\*2)?)', r'sum((\1\2 for x in d), Fraction(0))', e)
    return eval(e, {'math': math, 'Fraction': Fraction, 'd': d, 'n': len(d), 'xb': xb, 'Sxx': sxx})
rnd, ok_m, ok_x, ok_s = random.Random(18), True, True, True
for _ in range(40):
    d = [Fraction(rnd.randint(100, 250), 100) for _ in range(rnd.randint(2, 60))]
    try:
        xb = over(form[XB][0], d)
        sxx = [over(f, d, xb) for f in form['Sxx']]
        ok_m &= xb == statistics.mean(d)
        ok_x &= len(sxx) == 2 and sxx[0] == sxx[1] == statistics.pvariance(d) * len(d)
        ok_s &= math.isclose(over(form[SG][0], d, xb, sxx[0]), statistics.pstdev(d), rel_tol=1e-12)
    except Exception: ok_m = ok_x = ok_s = False
check('data: x-bar = sum x / n is statistics.mean (40 random samples)', ok_m)
check('data: both Sxx forms are the same number, n x statistics.pvariance', ok_x)
check('data: %s = root(Sxx / n) is statistics.pstdev' % SG, ok_s)

# Jun24 Q14 (350 households, sum x = 945000, sum x^2 = 2607500000; mark scheme: (a) 2700, (b) 400, no range), with the
# lines the novice's keys from HOME draw: sum x^2 needs the second Sxx form
check('Jun24 Q14 the novice\'s keys: HOME CATALOG MEAN, the sums row, EXE: the label and both lines', SUMS in mean_rows and
      all(l in sums_home for l in (SUMS, SUMS2, SUMS3)), '-> %r %r' % (mean_rows, sums_home))
check('Jun24 Q14 HOME CATALOG MEAN DOWN EXE (one DOWN, as replayed): the sums row, not Normal (MEAN doesn\'t list it)',
      all(l in mean_down for l in (SUMS, SUMS2, SUMS3)) and NORMAL not in mean_rows, '-> %r %r' % (mean_rows, mean_down))
f24 = forms(sums_home)
put24 = lambda e: re.sub(r'\bn\b', '350', e.replace(SUMG + 'x' + SQ2, '2607500000').replace(SUMG + 'x', '945000'))
mean24 = put24(f24.get(XB, [''])[0])
sxx24 = put24(f24.get('Sxx', ['', ''])[-1])
sd24 = put24(f24.get(SG, [''])[0]).replace('Sxx', '(%s)' % sxx24)
inner = sd24[len(ROOT) + 1:-1] if sd24.startswith(ROOT + '(') and sd24.endswith(')') else ''
ev = lambda e: eval(re.sub(r'(\d+)', r'Fraction(\1)', e).replace(SQ2, '**2').replace(DIV, '/'), {'Fraction': Fraction})
var24 = ev(inner) if inner else None
check('Jun24 Q14(a) B1: %s = 945000 %s 350 = 2700' % (XB, DIV), mean24 == '945000 %s 350' % DIV and ev(mean24) == 2700, '-> %r' % mean24)
check('Jun24 Q14(b) M1: Sxx = 2607500000 - (945000)%s %s 350 = 56000000, %s = %s(Sxx %s 350)' % (SQ2, DIV, SG, ROOT, DIV),
      sxx24 == '2607500000 - (945000)%s %s 350' % (SQ2, DIV) and ev(sxx24) == 56000000 and inner.endswith(') %s 350' % DIV),
      '-> %r %r' % (sxx24, sd24))
# 175 households at 2300 and 175 at 3100 have the question's sums; python's population SD of them is the mark scheme's 400
d24 = [2300] * 175 + [3100] * 175
check('Jun24 Q14(b) A1: %s = %s160000 = 400 exactly = statistics.pstdev of 350 values with the question\'s sums' % (SG, ROOT),
      var24 == 160000 and math.isqrt(int(var24)) == 400 and 400 ** 2 == var24 and statistics.pstdev(d24) == 400 and
      (sum(d24), sum(x * x for x in d24)) == (945000, 2607500000), '-> %r = %r' % (sd24, var24))
check('Jun24 Q14(b): the old n-1 line gave %s(56000000 %s 349) = 400.57, 401 to 3 s.f. (A0: the mark scheme has no range)' % (ROOT, DIV),
      round(math.sqrt(56000000 / 349), 2) == 400.57 and round(math.sqrt(56000000 / 349)) == 401 and
      not any('n-1' in l for l in sums_home), '-> %r' % sums_home)
# what the novice types: the screen's sigma line with the numbers put in, as Calculate's keys (SQRT opens the root)
KEY = {'-': 'MINUS', DIV: 'DIV', '(': 'LPAR', ')': 'RPAR', '^': 'SQUARE'}
keys = 'HOME OK SQRT ' + ' '.join(KEY.get(ch, ch) for ch in inner.replace(' ', '').replace(SQ2, '^')) + ' EXE' if inner else ''
got = [t for x, y, t in run(keys, maths=True) if re.fullmatch(r'\d+(\.\d+)?', t)] if keys else []
check('Jun24 Q14(b): the screen\'s %s line typed in Calculate from HOME gives %s (400: the A1)' % (SG, got[-1] if got else '?'),
      got[-1:] == ['400'], '-> %r %r' % (keys, got))

# 7. Jun22 Q16(c), Q18(b)(iii): the rule as the screen says it after INDEPENDE EXE ('lhs = rhs', no 'Both:')
got = pops[[w for w, _ in POP].index('INDEPENDE')]
rule = [l.removesuffix(SOON).split(' = ') for l in got if l.startswith('P(A and B) = ') and l.count(' = ') == 1]
lhs, rhs = rule[0] if rule else ('', '')
said_not = any('not equal' in l and l.endswith('not independent') for l in got)
put = lambda e, a, b: eval(e.replace('P(A)', repr(a)).replace('P(B)', repr(b)).replace(TIMES, '*'), {'Fraction': Fraction})
# Q18(b)(iii): A and B = each athlete between 1.70 and 1.90 m, 0.3351 from (b)(ii); the mark scheme's 0.335^2 = 0.112
both = put(rhs, Fraction('0.3351'), Fraction('0.3351')) if rhs else None
check('Q18(b)(iii) B1F: both = 0.3351 %s 0.3351 = 0.11229 -> 0.112' % TIMES, lhs == 'P(A and B)' and
      both == Fraction('0.11229201') and round(float(both), 3) == round(0.335 ** 2, 3) == 0.112, '-> %r = %r' % (lhs, rhs))
# "both" of two picks at random: counting the ordered pairs of a 6-outcome space gives P(A) x P(B) for every A, B
S = range(6)
picks = all(Fraction(sum(i in A and j in B for i in S for j in S), 36) == put(rhs, P(A), P(B)) for A in subsets for B in subsets) if rhs else False
check('two picks at random: P(first in A and second in B) by counting 36 pairs = the screen\'s P(A) %s P(B)' % TIMES, picks)
# Q16(c): 240 households, C 153, T 45, C and T 21 (the question's table)
n, c, t, ct = 240, 153, 45, 21
prod, joint = (put(rhs, Fraction(c, n), Fraction(t, n)), Fraction(ct, n)) if rhs else (None, None)
check('Q16(c) M1: P(C) %s P(T) = 153/240 %s 45/240 = 153/1280 = 0.1195' % (TIMES, TIMES), prod == Fraction(153, 1280) and
      round(float(prod), 4) == 0.1195, '-> %r' % prod)
check('Q16(c) R1: P(C and T) = 21/240 = 0.0875 not= 0.1195, and the screen says not equal: not independent',
      joint == Fraction(7, 80) and joint != prod and said_not, '-> %r %r' % (joint, got))
# the screen's test agrees with the conditional one (the mark scheme's other route: P(T given C) = 21/153 not= 45/240),
# on Q16's numbers, on a table that is independent (240, 120, 60, 30) and on random tables
rnd = random.Random(16)
tables = [(240, 153, 45, 21), (240, 120, 60, 30)] + [(m, m // 3, m // 4, m // 12) for m in (12, 24, 240)]
for _ in range(300):
    m = rnd.randint(2, 300); a = rnd.randint(1, m); b = rnd.randint(1, m)
    tables.append((m, a, b, rnd.randint(max(0, a + b - m), min(a, b))))
agree = bool(rhs) and all((Fraction(ab, m) == put(rhs, Fraction(a, m), Fraction(b, m))) == (Fraction(ab, a) == Fraction(b, m))
                          for m, a, b, ab in tables)
check('product test = conditional test, P(B given A) = P(B), on %d tables (Q16 not independent, 240/120/60/30 independent)'
      % len(tables), agree and Fraction(21, 153) != Fraction(45, 240) and put(rhs, Fraction(120, 240), Fraction(60, 240)) == Fraction(30, 240))

# 8. Jun22 Q18(d): the rule as the screen says it after COMPARE EXE ('Bigger <statistic>/<box plot's>: <what that group is>');
# Jun22 gives means and SDs, so the data's statistic (before the slash)
got = pops[[w for w, _ in POP].index('COMPARE')]
rule = {m.group(1): m.group(4) for m in (re.match(CMPRULE, l) for l in got) if m}
# Summer: the question's stem (mean 1.78, standard deviation 0.23); Winter: (c) from sum h = 69.2, sum (h - h-bar)^2 = 2.81,
# n = 40, worked out here (the mark scheme takes [0.265, 0.27]: root(2.81/40) = 0.265, the row's, or root(2.81/39) = 0.268)
summer = {'mean': Fraction('1.78'), 'SD': Fraction('0.23')}
winter = {'mean': Fraction('69.2') / 40, 'SD': math.sqrt(2.81 / 40)}
check('Q18(c) values used: Winter mean 69.2/40 = 1.73, SD root(2.81/40) = 0.265',
      winter['mean'] == Fraction('1.73') and round(winter['SD'], 3) == 0.265)
def write(sd):                              # what the student writes from the rule: the group with the bigger value
    w = dict(winter, SD=sd)
    return {k: '%s athletes are %s' % ('Summer' if summer[k] > w[k] else 'Winter', v) for k, v in rule.items()}
# the mark scheme's two E1F, written by hand: Summer taller on average; Winter heights more varied (Summer less varied)
want = {'mean': 'Summer athletes are higher on average', 'SD': 'Winter athletes are more spread'}
for sd in (math.sqrt(2.81 / 39), math.sqrt(2.81 / 40)):
    check('Q18(d) E1F E1F: 1.78 > 1.73 and %.3f > 0.23: Summer higher on average, Winter more spread, as the mark scheme'
          % sd, write(sd) == want,
          '-> %r' % write(sd))
said_cmp = [rule.get('mean', ''), rule.get('SD', '')]
check('Q18(d): "on average" in the mean line; "varied"/"spread" in the SD line (the mark scheme\'s words)',
      'on average' in said_cmp[0] and ('varied' in said_cmp[1] or 'spread' in said_cmp[1]), '-> %r' % said_cmp)
check('Q18(d): no word the mark scheme refuses ("range", "variety", "general") on the row',
      CMP in got and not any(b in l.lower() for l in got for b in ('range', 'variety', 'general')), '-> %r' % got)
# the sentences are true of the question's model: Winter, N(1.73, 0.265^2), has more of its heights beyond any distance
# from its mean than Summer, N(1.78, 0.23^2), and Summer's middle (median) is higher
S_, W_ = statistics.NormalDist(1.78, 0.23), statistics.NormalDist(1.73, math.sqrt(2.81 / 40))
check('Q18(d) model: P(|W - 1.73| > k) > P(|S - 1.78| > k) for k = 0.01 .. 1, and S\'s median > W\'s',
      all(2 * W_.cdf(1.73 - k / 100) > 2 * S_.cdf(1.78 - k / 100) for k in range(1, 101)) and S_.median > W_.median)

# 9. Jun22 Q11: X ~ N(14, 0.35); circle the SD: 0.12 / 0.35 / 0.59 / 1.78 (mark scheme B1: 0.59)
check('Jun22 Q11: STANDARD, the Normal row (row %d), EXE: N(mu, sigma^2), sigma^2 = variance, sigma = root(2nd)'
      % (lists['STANDARD'].index(NORMAL) + 1 if NORMAL in lists['STANDARD'] else 0),
      all(l in std for l in (NORMAL, NRM2, NRM3)), '-> %r' % std)
check('Jun22 Q11 the novice\'s keys: HOME CATALOG STANDARD, the Normal row, EXE: the same lines', NORMAL in home_rows and
      all(l in std_home for l in (NORMAL, NRM2, NRM3)), '-> %r %r' % (home_rows, std_home))
for word, seen in (('STANDARD', std_down), ('DEVIATION', dev_down)):
    check('Jun22 Q11 the keys as played: HOME CATALOG %s DOWN EXE: the Normal row\'s lines, none of the sums row\'s' % word,
          all(l in seen for l in (NORMAL, NRM2, NRM3)) and not any(l in seen for l in (SUMS, SUMS2, SUMS3)), '-> %r' % seen)
check('+ off: STANDARD DOWN EXE draws no Normal line', not any(n in t for t in off4 for n in (NRM2, NRM3, 'Search')),
      '-> %r' % off4)
# the screen's N(...) lined up with the question's, place by place; what each place is, read from the same line
nform = next((l for l in std if l.startswith('N(')), '')
m = re.match(r'N\(([^,]+), ([^)]+)\): (.*)$', nform)
slots, says = ([m.group(1), m.group(2)], dict(p.split(' = ', 1) for p in m.group(3).rstrip(',').split(', ') if ' = ' in p)) if m else ([], {})
put = dict(zip(slots, ('14', '0.35')))
check('Jun22 Q11: N(14, 0.35) on N(%s, %s%s): 14 is the mean, 0.35 is %s%s = the variance (not %s)' % (MU, SG, SQ2, SG, SQ2, SG),
      put == {MU: '14', SG + SQ2: '0.35'} and says.get(MU) == 'mean' and says.get(SG + SQ2) == 'variance', '-> %r %r' % (put, says))
# what the student types for sigma: the screen's root(2nd) with the 2nd number put in, as Calculate's keys
rule = next((l for l in std if l.startswith(SG + ' = standard deviation = ')), '')
typed = rule.split(' = ')[-1].replace('2nd', put.get(slots[1], '') if slots else '')
mm = re.fullmatch(re.escape(ROOT) + r'\(([0-9.]+)\)', typed)
keys = 'HOME OK SQRT ' + ' '.join({'.': 'DOT'}.get(ch, ch) for ch in mm.group(1)) + ' EXE' if mm else ''
got = [t for x, y, t in run(keys, maths=True) if re.fullmatch(r'\d+\.\d+', t)] if keys else []
sd = float(got[-1]) if got else 0
circles = [0.12, 0.35, 0.59, 1.78]
check('Jun22 Q11 B1: %s(0.35) typed in Calculate = %s = math.sqrt(0.35) -> 0.59, the only circle it rounds to' % (ROOT, got[-1] if got else '?'),
      typed == ROOT + '(0.35)' and abs(sd - math.sqrt(0.35)) < 1e-9 and [c for c in circles if c == round(sd, 2)] == [0.59],
      '-> %r %r %r' % (typed, keys, got))
nd = statistics.NormalDist(14, math.sqrt(0.35))
check('Jun22 Q11: 0.35 is the variance of N(14, 0.35), not its SD (an SD of 0.35 is a variance of 0.1225 -> the 0.12 circle)',
      math.isclose(nd.variance, 0.35) and round(nd.stdev, 2) == 0.59 and round(0.35 ** 2, 2) == 0.12 != 0.35)

# 10. Jun22 Q12: box plot of minutes late, its lines labelled 1, 4, 6, 17, 23 (read from the paper's diagram, left to right);
# circle negatively skewed / normal / positively skewed / symmetrical (mark scheme B1: positively skewed)
check('Jun22 Q12 the novice\'s keys: HOME CATALOG SKEWED EXE: the box plot row and both lines',
      all(l in skew_home for l in (BOXP, BOXP2, BOXP3)), '-> %r' % skew_home)
check('+ off: SKEWED EXE draws no row or line', not any(n in t for t in off5 for n in (BOXP, BOXP2, BOXP3, 'Search')),
      '-> %r' % off5)
# what the student reads off the screen: the five names in the label, the rule 'A-B > C-D: word', then '<: word, =: word'
got = pops[[w for w, _ in POP].index('SKEWED')]
names = next((l.split(': ', 1)[1].split(', ') for l in got if l.startswith('Box plot: ')), [])
m = next((re.match(r'(\w+)-(\w+) > (\w+)-(\w+): (.+)$', l) for l in got if re.match(r'\w+-\w+ > ', l)), None)
diffs, word = (((m.group(1), m.group(2)), (m.group(3), m.group(4))), {'>': m.group(5)}) if m else ((), {})
for l in got:
    if l.startswith('<: '): word.update(p.split(': ', 1) for p in l.split(', '))
def shape(plot, at=None):                   # the screen's rule on a plot's numbers, drawn left to right, named as the label
    v = dict(zip(at or names, plot))
    if len(diffs) != 2 or any(n not in v for d in diffs for n in d): return None
    a, b = (v[d[0]] - v[d[1]] for d in diffs)
    return word.get('>' if a > b else '<' if a < b else '=')
check('Jun22 Q12: the label names the plot\'s five lines in the order drawn (min, Q1, Med, Q3, max), the rule Q3-Med vs Med-Q1',
      names == ['min', 'Q1', 'Med', 'Q3', 'max'] and diffs == (('Q3', 'Med'), ('Med', 'Q1')), '-> %r %r' % (names, diffs))
q12 = [1, 4, 6, 17, 23]
check('Jun22 Q12 B1: 1, 4, 6, 17, 23 -> Q3-Med = 17-6 = 11 > Med-Q1 = 6-4 = 2: positive skew, the "positively skewed" circle',
      17 - 6 == 11 > 6 - 4 == 2 and shape(q12) == 'positive skew', '-> %r' % shape(q12))
# a novice told only "Q1, Med, Q3" could take the first three numbers: 6-4 = 2 < 4-1 = 3, the wrong circle
check('Jun22 Q12: the rule on the first three numbers read as Q1, Med, Q3 gives 6-4 = 2 < 4-1 = 3, negative skew (why the label names all five)',
      shape(q12[:3], ['Q1', 'Med', 'Q3']) == 'negative skew' and shape(q12) == 'positive skew', '-> %r' % shape(q12[:3], ['Q1', 'Med', 'Q3']))
# the other two circles: a symmetric plot (box 5 to 11, median 8) and a negatively skewed one (median 18 near Q3 20)
check('box plot 2, 5, 8, 11, 14: 11-8 = 3 = 8-5: symmetrical', shape([2, 5, 8, 11, 14]) == 'symmetrical',
      '-> %r' % shape([2, 5, 8, 11, 14]))
check('box plot 1, 10, 18, 20, 23: 20-18 = 2 < 18-10 = 8: negative skew', shape([1, 10, 18, 20, 23]) == 'negative skew',
      '-> %r' % shape([1, 10, 18, 20, 23]))
# the rule's direction against distributions whose skew is known: exponential (moment skewness +2: positive), its mirror
# image (negative), the Normal (symmetrical); exact quartiles -ln(1-p), whiskers at the 1% and 99% points
expq = lambda p: -math.log(1 - p)
expo = [expq(p) for p in (0.01, 0.25, 0.5, 0.75, 0.99)]
nd = statistics.NormalDist(14, 0.6)
md = Fraction(nd.median)                    # exact: the Normal's points mirror about the median (inv_cdf's last digit aside)
norm = [md + k * (Fraction(nd.inv_cdf(p)) - md) for k, p in ((-1, 0.99), (-1, 0.75), (0, 0.5), (1, 0.75), (1, 0.99))]
check('exponential: Q3-Med = ln 2 > Med-Q1 = ln 1.5: positive skew; its mirror: negative skew; Normal: symmetrical',
      math.isclose(expo[3] - expo[2], math.log(2)) and math.isclose(expo[2] - expo[1], math.log(1.5)) and
      shape(expo) == 'positive skew' and shape([-x for x in reversed(expo)]) == 'negative skew' and
      all(math.isclose(float(v), nd.inv_cdf(p)) for v, p in zip(norm, (0.01, 0.25, 0.5, 0.75, 0.99))) and shape(norm) == 'symmetrical',
      '-> %r %r %r' % (shape(expo), shape([-x for x in reversed(expo)]), shape(norm)))

# 11. Jun22 Q15(a): "Researchers are investigating ... adults on the electoral register of a town. They select every 100th
# adult from the electoral register". Mark scheme B1 "Adults on the electoral register": people, names or members allowed
# for adults; must see electoral register (written by hand from the mark scheme)
B1 = lambda a: 'electoral register' in a.lower() and any(w in a.lower() for w in ('adult', 'people', 'name', 'member'))
check('Jun22 Q15(a) the novice\'s keys: HOME CATALOG POPULATION EXE: the population row and both lines',
      all(l in pop_home for l in (POPN, POPN2, POPN3)), '-> %r' % pop_home)
check('+ off: POPULATION EXE draws no row or line', not any(n in t for t in off6 for n in (POPN, POPN2, POPN3, 'Search')),
      '-> %r' % off6)
# what the student writes: the screen's line with the question's sample put in, ___ = who is picked, the list = where from
got = pops[[w for w, _ in POP].index('POPULATION')]
fill = next((l for l in got if '___' in l and 'the list' in l), '')
q15 = 'They select every 100th adult from the electoral register for their investigation.'
m = re.search(r'select every \w+ (\w+) from (the [\w ]+?) for', q15)
said_from = any(l.endswith('the sample is from:') for l in got)
answer = re.sub(r' \([^()]*\)$', '', fill).replace('___', m.group(1) + 's').replace('the list', m.group(2))
check('Jun22 Q15(a) B1: the group the sample is from, all ___ on the list -> "all adults on the electoral register"',
      said_from and answer == 'all adults on the electoral register' and B1(answer), '-> %r %r' % (answer, got))
check('Jun22 Q15(a): "all adults in the town" (no list named) is B0; the line names the list, and "(sampling frame)" is that list',
      not B1('all adults in the town') and B1(answer) and fill.endswith('on the list (sampling frame)'), '-> %r' % fill)
got = pops[[w for w, _ in POP].index('CENSUS')]
check('CENSUS EXE: a census is "all of it" and the population is the whole group (a sample is part of it)',
      any('census: all of it' in l for l in got) and any(l.startswith('Whole group') for l in got), '-> %r' % got)
# 12. Jun22 Q16: "A sample of 240 households were asked which, if any, of the following animals they own as pets"; the
# table: C 153, D 70, T 45, C and D 48, C and T 21, D and T 32, C, D and T 17. (b) "A household is chosen at random from
# the sample. (i) Find the probability that the household owns a cat only." (the paper's Venn diagram prints 101 in the
# cat-only region) (c) "Determine whether a household owning a cat and a household owning a tortoise are independent".
# Mark scheme: (b)(i) B1 101/240, AWFW [0.42, 0.421]; (c) M1 153/240 x 45/240 = 153/1280, R1 21/240 not= 153/1280 so not
# independent (all figures correct). Expected values written by hand from it.
check('Jun22 Q16 the novice\'s keys: HOME CATALOG PROBABILIT EXE: the counts row and both lines',
      all(l in prob_home for l in (PCNT, PCNT2, PCNT3)), '-> %r' % prob_home)
check('+ off: PROBABILIT EXE draws no row or line', not any(n in t for t in off7 for n in (PCNT, PCNT2, PCNT3, 'Search')),
      '-> %r' % off7)
stem = 'A sample of 240 households were asked which, if any, of the following animals they own as pets'
table = {'C': 153, 'D': 70, 'T': 45, 'C and D': 48, 'C and T': 21, 'D and T': 32, 'C, D and T': 17}
diagram = {'C only': 101}                   # printed on the paper's Venn diagram
total_n = int(re.search(r'sample of (\d+)', stem).group(1))
# what the student writes from the screen's lines: 'P(..) = all of A / total' with the question's numbers put in; the total
# (everyone) is the sample's 240 households
got = pops[[w for w, _ in POP].index('PROBABILIT')]
one = next((l.split(' = ', 1)[1] for l in got if l.startswith('P(A) = ')), '')
two = next((l.split(' = ', 1)[1] for l in got if l.startswith('P(A and B) = ')), '')
def write(rhs, number):                     # the line with the counts put in: '153 / 240'
    return (rhs.replace(' (everyone)', '').replace('number in both', str(number)).replace('all of A', str(number))
            .replace('total', str(total_n)))
value = lambda e: eval(re.sub(r'\d+', lambda m: 'Fraction(%s)' % m.group(0), e.replace(DIV, '/')), {'Fraction': Fraction})
pc, pt, pct = write(one, table['C']), write(one, table['T']), write(two, table['C and T'])
check('Jun22 Q16(c): P(C) = 153 %s 240, P(T) = 45 %s 240 (line 2), P(C and T) = 21 %s 240 (line 3, the table\'s "C and T")'
      % (DIV, DIV, DIV), (pc, pt, pct) == ('153 %s 240' % DIV, '45 %s 240' % DIV, '21 %s 240' % DIV), '-> %r' % ((pc, pt, pct),))
# then the Independent events row (#28): P(A and B) = P(A) x P(B), "If not equal: not independent"
got = pops[[w for w, _ in POP].index('INDEPENDE')]
rule = next((l.removesuffix(SOON).split(' = ', 1)[1] for l in got if l.startswith('P(A and B) = ')), '')
said_not = any('not equal' in l and l.endswith('not independent') for l in got)
prod = eval(rule.replace('P(A)', repr(value(pc))).replace('P(B)', repr(value(pt))).replace(TIMES, '*'), {'Fraction': Fraction}) if rule and one else None
joint = value(pct) if two else None
check('Jun22 Q16(c) M1: P(C) %s P(T) = 153/240 %s 45/240 = 153/1280 = 0.1195' % (TIMES, TIMES),
      prod == Fraction(153, 1280) and round(float(prod), 4) == 0.1195, '-> %r' % prod)
check('Jun22 Q16(c) R1: P(C and T) = 21/240 = 7/80 = 0.0875 not= 153/1280, so not independent (the row\'s words)',
      joint == Fraction(7, 80) and float(joint) == 0.0875 and joint != prod and said_not, '-> %r %r' % (joint, prod))
pco = write(one, diagram['C only'])
check('Jun22 Q16(b)(i) B1: P(cat only) = 101 %s 240 = 0.4208, in the mark scheme\'s [0.42, 0.421]' % DIV,
      pco == '101 %s 240' % DIV and value(pco) == Fraction(101, 240) and 0.42 <= float(value(pco)) <= 0.421, '-> %r' % pco)
# counting: 240 households from the mark scheme's Venn regions (16(a): 17 in all three; 31, 4, 15 in two; 101, 7, 9 in
# one; 56 none), each equally likely when one is chosen at random
regions = {'CDT': 17, 'CD': 31, 'CT': 4, 'DT': 15, 'C': 101, 'D': 7, 'T': 9, '': 56}
homes = [set(k) for k, m in regions.items() for _ in range(m)]
count = lambda *pets: sum(all(p in h for p in pets) for h in homes)
check('counting 240 households: the table\'s C 153, T 45, C and T 21 are "all of A", "number in both"; cat only is 101',
      len(homes) == total_n == 240 and (count('C'), count('T'), count('C', 'T')) == (table['C'], table['T'], table['C and T'])
      and sum(h == {'C'} for h in homes) == diagram['C only'] and all(count(*k.replace(' and ', '').replace(', ', '')) == v
      for k, v in table.items()), '-> %r' % ((count('C'), count('T'), count('C', 'T')),))
check('chosen at random: P by counting = the lines\' values (153/240, 45/240, 21/240, 101/240); the total is the 240'
      ' households, not the table\'s sum 386', bool(one and two) and
      (Fraction(count('C'), len(homes)), Fraction(count('T'), len(homes)), Fraction(count('C', 'T'), len(homes)),
       Fraction(sum(h == {'C'} for h in homes), len(homes))) == (value(pc), value(pt), value(pct), value(pco))
      and sum(table.values()) == 386 != total_n, '-> %r' % ((value(pc), value(pt), value(pct)),) if one and two else '')
# the line's "all of A" (for Jun25 Q19's circles) is the same number on the table and on the diagram: the table's C is all of
# C, and on the mark scheme's Venn diagram C's four regions added; "cat only" is one region. Adding every column of the
# table with a C in it would be wrong (239)
allc = sum(m for k, m in regions.items() if 'C' in k)
check('Jun22 Q16: "all of A" is one number on the table and the diagram: all of C = 101 + 31 + 4 + 17 = 153 = the'
      ' table\'s C (not 153 + 48 + 21 + 17 = 239), all of "cat only" = 101',
      one == 'all of A %s total (everyone)' % DIV and allc == table['C'] == 153 and regions['C'] == diagram['C only']
      and sum(v for k, v in table.items() if 'C' in k) == 239, '-> %r %r' % (one, allc))

# 13. Jun23 Q13: "There are two types of coins in a money box: 20% are bronze coins, 80% are silver coins. Craig takes out
# a coin at random and places it back in the money box. Craig then takes out a second coin at random. (a) Find the
# probability that both coins were of the same type. (b) Find the probability that both coins are bronze, given that at
# least one of the coins is bronze." Mark scheme: (a) M1 P(both bronze) = 0.2 x 0.2 = 0.04 or P(both silver) = 0.8 x 0.8
# = 0.64, A1 0.68; (b) M1 P(at least one bronze) = 1 - 0.8 x 0.8 = 0.36, A1 0.04/0.36 = 1/9 (0.11 or better). Written
# by hand from it.
check('Jun23 Q13 the novice\'s keys: HOME CATALOG ATLEAST EXE: the row and both lines',
      all(l in alo_home for l in (ALO, ALO2, ALO3)), '-> %r' % alo_home)
check('Jun23 Q13(a) the novice\'s keys: HOME CATALOG SAME EXE: the same lines', all(l in same_home for l in (ALO, ALO2, ALO3)),
      '-> %r' % same_home)
check('Jun23 Q13: LEAST, the row (row %d, under leastn()), EXE: the same lines'
      % (lists['LEAST'].index(ALO) + 1 if ALO in lists['LEAST'] else 0), all(l in least for l in (ALO, ALO2, ALO3)), '-> %r' % least)
check('ONE, ON: the row is not listed (the "one-to-one" route to inverse() as before)', ALO not in lists['ONE'] + lists['ON'],
      '-> %r %r' % (lists['ONE'], lists['ON']))
check('+ off: ATLEAST EXE draws no row or line', not any(n in t for t in off8 for n in (ALO, ALO2, ALO3, 'Search')),
      '-> %r' % off8)
q13 = ('There are two types of coins in a money box: 20% are bronze coins, 80% are silver coins. Craig takes out a coin at'
       ' random and places it back in the money box. Craig then takes out a second coin at random.')
pb, ps = (Fraction(int(v), 100) for v in re.findall(r'(\d+)% are', q13))
# (a), what the student writes, from the screen after SAME EXE alone: "places it back" is the put-back line's case, so
# both bronze is P(A) x P(A) with A = bronze (one coin's chance), both silver the same with A = silver
got = pops[[w for w, _ in POP].index('SAME')]
put = next((l for l in got if l.startswith('Put back: P(both A) = ')), '')
rule = put.split(' = ', 1)[1] if put else ''
both = lambda p: eval(rule.replace('P(A)', repr(p)).replace(TIMES, '*'), {'Fraction': Fraction}) if rule else None
bb, ss = both(pb), both(ps)
check('Jun23 Q13(a) M1: "places it back", so the row\'s "%s" gives P(both bronze) = 0.2 %s 0.2 = 0.04, P(both silver) = 0.8'
      ' %s 0.8 = 0.64' % (put, TIMES, TIMES), 'places it back' in q13 and rule == 'P(A) %s P(A)' % TIMES
      and (pb, ps) == (Fraction(1, 5), Fraction(4, 5)) and (bb, ss) == (Fraction('0.04'), Fraction('0.64')), '-> %r' % ((bb, ss),))
# the Independent events row (BOTH, #28) says the same for two picks put back (independent): 0.2 x 0.2, 0.8 x 0.8
got = pops[[w for w, _ in POP].index('BOTH')]
irule = next((l.removesuffix(SOON).split(' = ', 1)[1] for l in got if l.startswith('P(A and B) = ')), '')
ib = lambda p: eval(irule.replace('P(A)', repr(p)).replace('P(B)', repr(p)).replace(TIMES, '*'), {'Fraction': Fraction}) if irule else None
check('Jun23 Q13: BOTH\'s Independent events row agrees with the put-back line (0.04, 0.64)', (ib(pb), ib(ps)) == (bb, ss) != (None, None),
      '-> %r' % ((ib(pb), ib(ps)),))
# the row's other lines as the screen says them after ATLEAST EXE; A = bronze, B = silver (the question's two types)
got = pops[[w for w, _ in POP].index('ATLEAST')]
same = next((l.split(': ', 1)[1] for l in got if l.startswith('Same type: ')), '')
alo = next((l.split(' = ', 1)[1].split(';')[0] for l in got if l.startswith('At least 1 = ')), '')
val = lambda e, d: eval(functools.reduce(lambda e, kv: e.replace(*kv), ((k, repr(v)) for k, v in d.items()), e)
                        .replace(DIV, '/'), {'Fraction': Fraction}) if e and None not in d.values() else None
pa = val(same, {'P(both A)': bb, 'P(both B)': ss})
# the box as 100 equally likely ordered picks (2 bronze, 8 silver of 10, the first put back): counted, not multiplied
box = 'BB' + 'S' * 8
picks = [(x, y) for x in box for y in box]
P2 = lambda f: Fraction(sum(map(f, picks)), len(picks))
check('Jun23 Q13(a) A1: same type = P(both A) + P(both B) = 0.04 + 0.64 = 0.68 = 17/25, as counting 100 picks',
      same == 'P(both A) + P(both B)' and pa == Fraction(17, 25) == P2(lambda p: p[0] == p[1]) and float(pa) == 0.68,
      '-> %r = %r' % (same, pa))
# (b): the label's "1 - P(none)"; no bronze of two coins is both silver (two types), the put-back line's 0.64; counting agrees
pn = val(alo, {'P(none)': ss})
check('Jun23 Q13(b) M1: P(at least one bronze) = 1 - P(none) = 1 - P(both silver) = 1 - 0.64 = 0.36, as counting 100 picks',
      alo == '1 - P(none)' and P2(lambda p: 'B' not in p) == ss and pn == Fraction(9, 25) == P2(lambda p: 'B' in p),
      '-> %r = %r' % (alo, pn))
# then the Conditional row (#14): A = both bronze, B = at least one bronze; both bronze is inside at least one bronze, so
# P(A and B) is P(both bronze) (counting: the pairs in both are the both-bronze pairs)
got = pops[[w for w, _ in POP].index('GIVEN')]
cond = next((l.split(' = ', 1)[1] for l in got if l.startswith('P(A given B) = ')), '')
pg = val(cond, {'P(A and B)': bb, 'P(B)': pn})
both_in = P2(lambda p: p == ('B', 'B') and 'B' in p) == bb
check('Jun23 Q13(b) A1: P(both bronze given at least one) = 0.04 %s 0.36 = 1/9 = 0.111, as counting (4 of 36 picks)' % DIV,
      both_in and pg == Fraction(1, 9) == Fraction(sum(p == ('B', 'B') for p in picks), sum('B' in p for p in picks))
      and round(float(pg), 2) == 0.11, '-> %r = %r' % (cond, pg))
# what the novice types in Calculate from HOME: the lines with the question's numbers put in (one coin's chance as a decimal)
dec = {pb: '0.2', ps: '0.8'}
pick2 = lambda p: rule.replace('P(A)', dec[p]).replace(' ', '') if rule else ''
expr_a = same.replace('P(both A)', pick2(pb)).replace('P(both B)', pick2(ps)).replace(' ', '') if same else ''
expr_b = alo.replace('P(none)', pick2(ps)).replace(' ', '') if alo else ''
expr_c = cond.replace('P(A and B)', pick2(pb)).replace('P(B)', '(' + expr_b + ')').replace(' ', '') if cond and expr_b else ''
CK = {'.': 'DOT', '+': 'PLUS', '-': 'MINUS', TIMES: 'MUL', DIV: 'DIV', '(': 'LPAR', ')': 'RPAR'}
calc = lambda e: [t for x, y, t in run('HOME OK ' + ' '.join(CK.get(ch, ch) for ch in e) + ' EXE', maths=True)
                  if re.fullmatch(r'\d*\.\d+', t)] if e else []
for name, e, want in (('(a) same type', expr_a, Fraction(17, 25)), ('(b) at least one bronze', expr_b, Fraction(9, 25)),
                      ('(b) both bronze given at least one', expr_c, Fraction(1, 9))):
    got = calc(e)
    check('Jun23 Q13%s: %s typed in Calculate from HOME = %s (%s)' % (name, e, got[-1] if got else '?', want),
          bool(got) and abs(float(got[-1]) - float(want)) < 1e-9, '-> %r' % got)
# (b) by line 2 (#132), the novice's keys HOME CATALOG GIVEN EXE: A = both bronze, B = at least one bronze, on the 100 picks.
# The both-bronze picks that are also at-least-one picks are all of them, so the top is P(both bronze), the put-back line's
# 0.04, not BOTH's P(A) x P(B) = 0.04 x 0.36 (the A0 trap); the bottom is the label's 0.36
a23 = {i for i, p in enumerate(picks) if p == ('B', 'B')}
b23 = {i for i, p in enumerate(picks) if 'B' in p}
top23, bot23 = (Fraction(len(PART2[k](a23, b23)), len(picks)) if k in PART2 else None for k in giv2)
check('Jun23 Q13(b) A1 from HOME (GIVEN EXE): line 2 "%s": the both-bronze picks that are also at-least-one picks, %s of 100 ='
      ' P(both bronze) = 0.04 (not 0.04 %s 0.36), over everyone in at least one bronze, 0.36: %s = 1/9 (the mark scheme; counting)'
      % (GIVEN3, len(a23 & b23), TIMES, line2(giv2, a23, b23)),
      GIVEN3 in given_home and top23 == bb == Fraction(1, 25) != bb * pn and bot23 == pn == Fraction(9, 25)
      and line2(giv2, a23, b23) == Fraction(1, 9) == pg, '-> %r %r' % (giv2, (top23, bot23)))
got = calc('0.04%s0.36' % DIV) if (top23, bot23) == (Fraction('0.04'), Fraction('0.36')) else []
check('Jun23 Q13(b) from HOME: line 2\'s 0.04 %s 0.36 typed in Calculate (the novice\'s keys) = %s (1/9; the mark scheme: 0.11 or'
      ' better)' % (DIV, got[-1] if got else '?'), bool(got) and abs(float(got[-1]) - 1 / 9) < 1e-9 and got[-1].startswith('0.11'),
      '-> %r' % got)
# the lines in general, by counting: at least one in A = 1 - none in A, for every event A of a 6-outcome space and two or
# three picks; same type = the "both" cases added, for random two-type boxes, put back or not
seqs = {k: list(product(range(6), repeat=k)) for k in (2, 3)}
ok_alo = bool(alo) and all(Fraction(sum(any(i in A for i in q) for q in seqs[k]), 6 ** k) ==
                           val(alo, {'P(none)': Fraction(sum(all(i not in A for i in q) for q in seqs[k]), 6 ** k)})
                           for k in (2, 3) for A in subsets)
rnd, ok_same, ok_put, bad_kept = random.Random(13), bool(same), bool(rule), 0
for _ in range(60):
    na, nb = rnd.randint(1, 9), rnd.randint(1, 9)
    box = 'A' * na + 'B' * nb
    for back in (True, False):
        pr = [(i, j) for i in range(len(box)) for j in range(len(box)) if back or i != j]
        cnt = lambda f: Fraction(sum(f(box[i], box[j]) for i, j in pr), len(pr))
        ok_same &= val(same, {'P(both A)': cnt(lambda x, y: x == y == 'A'), 'P(both B)': cnt(lambda x, y: x == y == 'B')}) == cnt(lambda x, y: x == y)
        # "Put back: P(both A) = P(A) x P(A)": holds for every box put back, and for none kept out (why the line says it)
        holds = all(both(Fraction(box.count(t), len(box))) == cnt(lambda x, y: x == y == t) for t in 'AB') if rule else False
        if back: ok_put &= holds
        else: bad_kept += not holds
check('counting: P(at least 1) = 1 - P(none) for every A on 6 outcomes, 2 and 3 picks; same type = P(both A) + P(both B)'
      ' on 60 random two-type boxes, put back or not', ok_alo and ok_same)
check('counting: the put-back line P(both A) = P(A) %s P(A) holds on all 60 boxes put back, and on none of them when the'
      ' first coin is kept out (%d of 60 differ)' % (TIMES, bad_kept), ok_put and bad_kept == 60)
# 14. Jun24 Q13: "The shaded region on one of the Venn diagrams below represents (A u C) n B. Identify this Venn diagram."
# Mark scheme B1: the bottom left box (the modified paper's third diagram). Q18: "the table of probabilities below": G and H
# 0.21, G and H' 0.18, G' and H 0.07, G' and H' 0.54. (a)(ii) "Find P[(G n H)']": M1 1 - P(G n H) or 0.07 + 0.18 + 0.54,
# A1 0.79; (a)(iii) "Find P(H | G')": M1 P(H n G')/P(G'), 0.07 or 0.61 seen, A1 7/61 or AWFW [0.11, 0.115]. Written by
# hand from the paper and the mark scheme
check('Jun24 Q13 the novice\'s keys: HOME CATALOG VENN EXE: the symbols row and both lines',
      all(l in venn_home for l in (VSYM, VSYM2, VSYM3)), '-> %r' % venn_home)
check('Jun24 Q18 the novice\'s keys: HOME CATALOG PROBABILIT, the row (row %d, under the counts row), EXE: the same lines'
      % (prob_rows.index(VSYM) + 1 if VSYM in prob_rows else 0), prob_rows[:1] == [PCNT] and all(l in vprob_home for l in (VSYM, VSYM2, VSYM3)),
      '-> %r %r' % (prob_rows, vprob_home))
check('Jun24 Q18 the novice\'s keys: HOME CATALOG EVENT, the row (row %d, under Independent events), EXE: the same lines'
      % (event_rows.index(VSYM) + 1 if VSYM in event_rows else 0), event_rows[:1] == [INDEP] and all(l in vevent_home for l in (VSYM, VSYM2, VSYM3)),
      '-> %r %r' % (event_rows, vevent_home))
check('PROBABILIT, DOWN to the row, EXE (from Calculate): the same lines', all(l in vprob for l in (VSYM, VSYM2, VSYM3)), '-> %r' % vprob)
got = pops[[w for w, _ in POP].index('VENN')]
check('the row draws Casio\'s own cap (E6 C4) and cup (E6 C3), as the paper prints them: no ASCII stand-in',
      sum(l.count(CAP) for l in got) == 2 and sum(l.count(CUP) for l in got) == 2 and not any(' n ' in l or ' u ' in l for l in got), '-> %r' % got)
# crif1: the first rows of our main for these words (Lines and Points, Casio's Not(), Area)
for ws, cmd in ((('INTERSECTI', 'INTERSECT'), 'Lines and Points  Equation'), (('NOT', 'NOTATION'), 'Not()'), (('SET',), FNRANGE), (('REGION',), 'Area  Equation')):
    check('%s: %s first as before, the row never listed' % ('/'.join(ws), cmd.split('(')[0]),
          all(pure[w][:1] == [cmd] and VSYM not in pure[w] for w in ws), '-> %r' % [pure[w] for w in ws])
check('SETS, SHADED, DIAGRAM (Paper 1/2\'s area words), ONE (one-to-one, inverse()): the row is not listed',
      not any(VSYM in pure[w] for w in ('SETS', 'SHADED', 'DIAGRAM', 'ONE')), '-> %r' % [pure[w] for w in ('SETS', 'SHADED', 'DIAGRAM', 'ONE')])
check('+ off: VENN EXE draws no row or line', not any(n in t for t in off9 for n in (VSYM, VSYM2, VSYM3, 'Search')), '-> %r' % off9)
# what the student writes: the question's symbols (the paper's cap U+2229 and cup U+222A are Casio's E6 C4 and E6 C3)
# swapped for the words the screen gives them
l2 = next((l for l in got if l.startswith('A' + CAP)), '')
l3 = next((l for l in got if l.startswith("A'")), '')
sym = {m.group(1): m.group(2) for m in re.finditer(r'A(\S+?)B: A (\w+) B', l2)}
m1, m2 = re.search(r"A'\s*: (\w+) A", l3), re.search(r'P\(A(.)B\): P\(A (\w+) B\)', l3)
prime, bar = (m1.group(1) if m1 else '?'), (m2.groups() if m2 else ('|', '?'))
def say(expr):
    e = expr.replace('\u2229', CAP).replace('\u222a', CUP)
    e = re.sub(r"(\([^()]*\)|[A-Z])'", r'(%s \1)' % prime, e)          # X' -> (not X)
    for k, v in sym.items(): e = e.replace(k, ' %s ' % v)
    return re.sub(r'\s+', ' ', e.replace(bar[0], ' %s ' % bar[1])).replace('( ', '(').replace(' )', ')').strip()
def truth(e, env):                          # the words as python logic; words that aren't logic: no region, no cell
    try: return bool(eval(e, {'__builtins__': {}}, env))
    except Exception: return False
q13, q18b, q18c = say('(A \u222a C) \u2229 B'), say("(G \u2229 H)'"), say("H | G'")
check('Jun24 the screen\'s words: (A u C) n B = "(A or C) and B", (G n H)\' = "(not (G and H))", H | G\' = "H given (not G)"',
      (q13, q18b, q18c) == ('(A or C) and B', '(not (G and H))', 'H given (not G)'), '-> %r %r' % ((q13, q18b, q18c), sym))
# Q13: the four diagrams as the paper shades them, each region named by the sets it is in ('AB': in A and B, not C)
diagrams = [{'A', 'AB', 'AC', 'ABC', 'C', 'BC'}, {'B', 'AB', 'BC', 'ABC', 'C', 'AC'}, {'AB', 'ABC', 'BC'}, {'AB', 'ABC', 'AC'}]
regions = ['', 'A', 'B', 'C', 'AB', 'AC', 'BC', 'ABC']
inside = lambda e: {r for r in regions if truth(e, {k: k in r for k in 'ABC'})}
pick = [i + 1 for i, d in enumerate(diagrams) if d == inside(q13)]
check('Jun24 Q13 B1: in B and in A or C is shaded only on the third diagram (the mark scheme\'s bottom left box)',
      pick == [3] and inside(q13) == {'AB', 'BC', 'ABC'}, '-> %r %r' % (pick, sorted(inside(q13))))
# Q18: the table's four cells, (in G, in H); a table of probabilities adds to 1, so "all of A / total" is the cells' sum
cells = {(True, True): Fraction('0.21'), (True, False): Fraction('0.18'), (False, True): Fraction('0.07'), (False, False): Fraction('0.54')}
prob = lambda e: sum(p for (g, h), p in cells.items() if truth(e, {'G': g, 'H': h}))
the = [k for k in cells if truth(q18b, {'G': k[0], 'H': k[1]})]
pb = prob(q18b)
check('Jun24 Q18(a)(ii) M1 A1: not (G and H) = the other three cells, 0.18 + 0.07 + 0.54 = 0.79 = 1 - 0.21',
      sum(cells.values()) == 1 and sorted(the) == [(False, False), (False, True), (True, False)] and pb == Fraction('0.79') == 1 - cells[(True, True)],
      '-> %r = %r' % (q18b, pb))
# (a)(iii): "given" -> the Conditional row (#14): P(A given B) = P(A and B) / P(B), A = H, B = not G
cond = next((l.split(' = ', 1)[1] for l in pops[[w for w, _ in POP].index('GIVEN')] if l.startswith('P(A given B) = ')), '')
a_ev, b_ev = q18c.split(' %s ' % bar[1]) if (' %s ' % bar[1]) in q18c else ('', '')
pbg = prob(b_ev) if b_ev else 0              # no event the words name: nothing to divide by
pc = val(cond, {'P(A and B)': prob('(%s) and %s' % (a_ev, b_ev)) if a_ev else None, 'P(B)': pbg or None})
check('Jun24 Q18(a)(iii) M1 A1: P(H given not G) = P(H and not G) %s P(not G) = 0.07 %s 0.61 = 7/61 = 0.1148, in [0.11, 0.115]' % (DIV, DIV),
      cond == 'P(A and B)%sP(B)' % DIV and pbg == Fraction('0.61') and pc == Fraction(7, 61) and 0.11 <= float(pc) <= 0.115,
      '-> %r = %r' % (q18c, pc))
# counting: 100 employees built from the table (21, 18, 7, 54), one chosen at random
staff = [(g, h) for (g, h), p in cells.items() for _ in range(int(p * 100))]
check('counting 100 employees: P(not (G and H)) = 79/100 and P(H given not G) = 7 of the 61 not G, as the lines give',
      len(staff) == 100 and Fraction(sum(not (g and h) for g, h in staff), 100) == pb
      and pc is not None and Fraction(sum(h and not g for g, h in staff), sum(not g for g, h in staff)) == pc, '-> %r %r' % (pb, pc))
# 15. Jun24 Q12: "A random sample of 84 students was asked how many revision websites they had visited in the past month."
# Number of websites 0-7, frequency 1, 4, 18, 16, 5, 37, 2, 1. "Find the interquartile range ... Circle your answer": 3, 4,
# 19, 42. Mark scheme B1: circles the 1st answer, 3. Written by hand from the paper
Q12X, Q12F, Q12C = [0, 1, 2, 3, 4, 5, 6, 7], [1, 4, 18, 16, 5, 37, 2, 1], [3, 4, 19, 42]
data = sorted(x for x, f in zip(Q12X, Q12F) for _ in range(f))
half = len(data) // 2
med = lambda a: Fraction(a[(len(a) - 1) // 2] + a[len(a) // 2], 2)
q1, q3 = med(data[:half]), med(data[-half:])    # 1-Variable's rule (statmath.h, Q1Q3 Type Standard): each half's median
cum = lambda w: next(x for x, c in zip(Q12X, [sum(Q12F[:i + 1]) for i in range(8)]) if c >= w)   # OnData: first to reach
qe, qi = statistics.quantiles(data, n=4, method='exclusive'), statistics.quantiles(data, n=4, method='inclusive')
check('python: the 84 values, 1-Variable\'s rule Q1 = %s, Q3 = %s, IQR = %s = statistics.quantiles (both methods) = OnData'
      % (q1, q3, q3 - q1), len(data) == 84 and (q1, q3) == (2, 5) and (qe[0], qe[2]) == (qi[0], qi[2]) == (2, 5) and
      (cum(84 / 4), cum(3 * 84 / 4)) == (2, 5) and Q12C.index(q3 - q1) == 0, '-> %r %r' % (qe, qi))
check('Jun24 Q12 the novice\'s keys: HOME CATALOG INTERQUART, the row (row %d, under 1-Variable), EXE: the label and both lines'
      % (iq_rows.index(FREQT) + 1 if FREQT in iq_rows else 0), iq_rows[:1] == [ONEVAR] and all(l in freq_home for l in (FREQT, FREQT2, FREQT3)),
      '-> %r %r' % (iq_rows, freq_home))
check('+ off: FREQUENCY EXE draws no row or line', not any(n in t for t in off10 for n in (FREQT, FREQT2, FREQT3, 'Search')), '-> %r' % off10)
# the replay: what the lines say, done from HOME (HOME 4 = Statistics); each screen read for the next key
lines = lambda d: [''.join(t for x, yy, t in sorted(d) if yy == y) for y in sorted({y for x, y, t in d})]
m = re.match(r'Setup tab: (.+?) > (.+?) > (\d+),$', next((l for l in freq_home if l.startswith('Setup tab: ')), ''))
field, choice, lno = m.groups() if m else ('?', '?', '0')
m = re.match(r'then Results tab: TOOLS > (.+)$', next((l for l in freq_home if l.startswith('then Results tab: ')), ''))
tool = m.group(1) if m else '?'
enter = lambda v: ' '.join(str(v)) + ' EXE'
keys = 'HOME 4 ' + ' '.join(enter(x) for x in Q12X) + ' RIGHT ' + ' '.join(enter(f) for f in Q12F) + ' NEXTTAB'
setup = [t for x, y, t in sorted(run(keys), key=lambda r: r[1]) if x <= 18]          # the Setup tab's rows, the cursor on the first
k_setup = keys + ' DOWN' * (setup.index(field) if field in setup else 0) + ' OK'
pop = [t for x, y, t in sorted(run(k_setup), key=lambda r: r[1]) if x == 85]          # the popup's choices
k_setup += ' DOWN' * (pop.index(choice) if choice in pop else 0) + ' OK ' + enter(lno)
now = lines(run(k_setup))
check('Jun24 Q12: the line\'s "%s" is a Setup row, its popup offers "%s", and after %s EXE the row reads %s' % (field, choice, lno, field + ':List' + lno),
      field in setup and choice in pop and field + ':List' + lno in now, '-> %r %r %r' % (setup, pop, now))
res = lines(run(k_setup + ' NEXTTAB PGDOWN'))
check('Jun24 Q12: Results tab (PGDOWN) Q1=2, Med=4, Q3=5, as python', all(('%s=%s' % (n, v)) in res for n, v in (('Q1', q1), ('Med', 4), ('Q3', q3))),
      '-> %r' % res)
menu = [t for x, y, t in sorted(run(k_setup + ' NEXTTAB TOOLS'), key=lambda r: r[1]) if x == 67]
comment = lines(run(k_setup + ' NEXTTAB TOOLS' + ' DOWN' * (menu.index(tool) if tool in menu else 0) + ' OK OK'))   # its first row: Describe
iqr = lambda got: next((l.split('IQR=', 1)[1].split(',')[0].split('=')[-1] for l in got if 'IQR=' in l), '?')   # IQR=3 or IQR=Q3-Q1=5-2=3
check('Jun24 Q12: Results tab: TOOLS > %s says n=84 (the frequencies are used)' % tool, tool in menu and any(l.startswith('n=84,') for l in comment),
      '-> %r %r' % (menu, comment))
check('Jun24 Q12 B1: the screen says IQR=%s = python\'s Q3 - Q1 = 3, the paper\'s first choice (the mark scheme)' % iqr(comment),
      iqr(comment) == str(q3 - q1) == '3', '-> %r' % comment)
plain = lines(run(keys + ' NEXTTAB TOOLS' + ' DOWN' * (menu.index(tool) if tool in menu else 0) + ' OK OK'))
check('Jun24 Q12: the same keys without the Setup step say IQR=%s (the 8 values 0-7 alone), the paper\'s wrong second choice'
      % iqr(plain), iqr(plain) == '4' == str(Q12C[1]) and med(Q12X[4:]) - med(Q12X[:4]) == 4, '-> %r' % plain)
# 16. Jun24 Q18: "The director summarised the findings in the table of probabilities below": G and H 0.21, G and H' 0.18,
# G' and H 0.07, G' and H' 0.54. (a)(i) "Find P(G)": B1 0.39. (a)(ii) "Find P[(G n H)']": M1 1 - P(G n H) or 0.07 + 0.18
# + 0.54, A1 0.79. (a)(iii) "Find P(H | G')": M1 P(H n G') / P(G'), A1 7/61 or AWFW [0.11, 0.115]. (b) "Determine whether
# the events G and H are independent": M1 their P(G) x 0.28, R1 not independent. Written by hand from the paper and the
# mark scheme
check('Jun24 Q18 the novice\'s keys: HOME CATALOG PROBABILIT, the row (row %d, under the counts and Venn rows), EXE: the label and both lines'
      % (prob_rows.index(TOT1) + 1 if TOT1 in prob_rows else 0), prob_rows[:2] == [PCNT, VSYM] and all(l in tot_home for l in (TOT1, TOT2, TOT3)),
      '-> %r %r' % (prob_rows, tot_home))
check('TABLE (from Calculate), DOWN to the row by its text, EXE: the same lines', all(l in tot_table for l in (TOT1, TOT2, TOT3)),
      '-> %r %r' % (lists['TABLE'], tot_table))
check('PROBABILIT PGDOWN: FPD() is still listed, one row further down (6th: the row is 3rd; crif1: our main\'s 3rd row)', prob_pg2[-1:] == ['FPD(,,)  F Probability Density'] and TOT1 in prob_pg2,
      '-> %r' % prob_pg2)
check('+ off: PROBABILIT DOWN DOWN EXE draws no row or line', not any(n in t for t in off11 for n in (TOT1, TOT2, TOT3, 'Search')), '-> %r' % off11)
# what the student writes, from the lines as the screen says them: the counts row (#44) with the table's cells as "all of
# A" and this row's total, this row's complement, the Venn row's words (14), the Conditional (#14) and Independent events
# (#28) rows. The cells the words pick come from the table, as in 14
m = re.match(r'Probabilities \(table, Venn\) add to (\d+),$', next((l for l in tot_home if l.startswith('Probabilities (')), ''))
tot = Fraction(m.group(1)) if m else None
m = re.match(r"so P\(A'\) = P\((\w+) A\) = (.+)$", next((l for l in tot_home if l.startswith('so P(')), ''))
comp_word, comp = m.groups() if m else ('?', '')
got = pops[[w for w, _ in POP].index('PROBABILIT')]
one = next((l.split(' = ', 1)[1] for l in got if l.startswith('P(A) = ')), '')
two = next((l.split(' = ', 1)[1] for l in got if l.startswith('P(A and B) = ')), '')
num = lambda e: eval(re.sub(r'\d+(\.\d+)?', lambda g: "Fraction('%s')" % g.group(0), e.replace(DIV, '/').replace(TIMES, '*')),
                     {'Fraction': Fraction}) if e else None
dec = lambda p: '%.2f' % p                  # a cell or an answer as the student writes it: 0.21
def number_in(e):                           # the cells the words pick, in the table's order, added: '(0.21 + 0.18)'
    ps = [dec(p) for (g, h), p in sorted(cells.items(), reverse=True) if truth(e, {'G': g, 'H': h})]
    return '(%s)' % ' + '.join(ps) if len(ps) > 1 else ps[0] if ps else '?'
# the total (everyone): every employee once, whose probabilities add to the row's 1
written = lambda rhs, e: (rhs.replace(' (everyone)', '').replace('number in both', number_in(e)).replace('all of A', number_in(e))
                          .replace('total', str(tot))) if rhs and tot is not None else ''
pg = written(one, 'G')
check('Jun24 Q18(a)(i) B1: P(G) = all of G %s total = (0.21 + 0.18) %s 1 = 0.39, the total 1 read from the row (python: the'
      ' four cells add to 1)' % (DIV, DIV), tot == 1 == sum(cells.values()) and pg == '(0.21 + 0.18) %s 1' % DIV
      and num(pg) == Fraction('0.39') == cells[(True, True)] + cells[(True, False)], '-> %r = %r' % (pg, num(pg)))
# (a)(ii): (G n H)' in the Venn row's words is "(not (G and H))"; this row's "P(not A) = 1 - P(A)" with A = G and H, whose
# probability is the counts row's "number in both / total"
inner = re.fullmatch(r'\(%s \((.+)\)\)' % comp_word, q18b)
pgh = num(written(two, inner.group(1))) if inner else None
w2 = comp.replace('P(A)', dec(pgh)) if comp and pgh is not None else ''
check('Jun24 Q18(a)(ii) M1 A1: P(not (G and H)) = 1 - P(G and H) = 1 - 0.21 = 0.79 (the mark scheme\'s line; python: the'
      ' other three cells)', comp_word == prime == 'not' and pgh == Fraction('0.21') and w2 == '1 - 0.21' and num(w2) == Fraction('0.79')
      == cells[(True, False)] + cells[(False, True)] + cells[(False, False)] == pb, '-> %r %r = %r' % (q18b, w2, num(w2)))
# (a)(iii): "H given (not G)"; the Conditional row's P(A and B) / P(B), P(H and not G) from the counts row, P(not G) from this
# row and (a)(i)'s P(G)
a_ev, b_ev = q18c.split(' given ') if ' given ' in q18c else ('', '')
mb = re.fullmatch(r'\(%s (\w+)\)' % comp_word, b_ev)
pab = num(written(two, '%s and %s' % (a_ev, b_ev))) if a_ev else None
w3 = comp.replace('P(A)', dec(num(pg))) if comp and pg and mb and mb.group(1) == 'G' else ''
pnotg = num(w3)
p3 = val(cond, {'P(A and B)': pab, 'P(B)': pnotg})
check('Jun24 Q18(a)(iii) M1 A1: P(H and not G) %s P(not G) = 0.07 %s (1 - 0.39) = 0.07 %s 0.61 = 7/61 = 0.1148 (python: 0.07 %s'
      ' (0.07 + 0.54))' % (DIV, DIV, DIV, DIV), cond == 'P(A and B)%sP(B)' % DIV and pab == Fraction('0.07') and w3 == '1 - 0.39'
      and pnotg == Fraction('0.61') and p3 == Fraction(7, 61) == cells[(False, True)] / (cells[(False, True)] + cells[(False, False)])
      and 0.11 <= float(p3) <= 0.115, '-> %r %r %r' % (q18c, w3, p3))
# (b): the Independent events row, P(G) from (a)(i), P(H) and P(G and H) from the counts row with the row's total
got = pops[[w for w, _ in POP].index('INDEPENDE')]
rule = next((l.removesuffix(SOON).split(' = ', 1)[1] for l in got if l.startswith('P(A and B) = ')), '')
said_not = any('not equal' in l and l.endswith('not independent') for l in got)
ph = num(written(one, 'H'))
prod = val(rule.replace(TIMES, '*'), {'P(A)': num(pg), 'P(B)': ph}) if rule else None
check('Jun24 Q18(b) M1 R1: P(G) %s P(H) = 0.39 %s (0.21 + 0.07) = 0.39 %s 0.28 = 0.1092 not= P(G and H) = 0.21, so not independent'
      ' (the row\'s words; python on the cells)' % (TIMES, TIMES, TIMES), written(one, 'H') == '(0.21 + 0.07) %s 1' % DIV
      and ph == Fraction('0.28') and prod == Fraction('0.1092') == (cells[(True, True)] + cells[(True, False)]) * (cells[(True, True)]
      + cells[(False, True)]) and pgh != prod and said_not, '-> %r %r %r' % (rule, ph, prod))
check('counting 100 employees (21, 18, 7, 54): P(G) = 39/100, P(H) = 28/100, P(G and H) = 21/100 = the lines\' values; '
      '39/100 x 28/100 not= 21/100', len(staff) == 100 and (Fraction(sum(g for g, h in staff), 100), Fraction(sum(h for g, h in staff), 100),
      Fraction(sum(g and h for g, h in staff), 100)) == (num(pg), ph, pgh) and num(pg) * ph != pgh, '-> %r' % ((num(pg), ph, pgh),))
# 17. Jun25 Q16: "The distance, in kilometres, travelled from home to work by 340 individuals is shown in the histogram"
# (frequency density, no scale). (a)(i) "Estimate the number of individuals who travel between 3 km and 5 km from home to
# work. Fully justify your answer": M1 the area of each bar (17, or 34 big squares, or 850 small ones), M1 their ratio (340 / 17
# = 20), M1 340 / 17 x 9.5 (or 340 / 34 x 19), A1 190. (a)(ii) E1 "The actual distance for each person is unknown" (or the
# distances are grouped). (b) B1 negative. (c) E1 "Class widths are different". The bars as read from the paper's grid (page 24;
# a big square is 0.5 km wide and 1 unit of frequency density high): 0.5-2.5 km height 1, 2.5-3.5 height 2, 3.5-4 height 3,
# 4-5.5 height 7, 5.5-6 height 2. Written by hand from the paper and the mark scheme
check('Jun25 Q16 the novice\'s keys: HOME CATALOG HISTOGRAM lists the two rows first, EXE: the first row\'s label and both lines',
      hist_rows[:2] == [HIST1, HIST2] and all(l in hist1_home for l in (HIST1, HIST1B, HIST1C)), '-> %r %r' % (hist_rows, hist1_home))
check('HOME CATALOG HISTOGRAM, DOWN to the second row by its text, EXE: its label and both lines (the same from Calculate)',
      all(l in hist2_home for l in (HIST2, HIST2B, HIST2C)) and all(l in hist2 for l in (HIST2, HIST2B, HIST2C)),
      '-> %r %r' % (hist2_home, hist2))
check('+ off: HISTOGRAM EXE and DOWN EXE draw no row or line',
      not any(n in t for t in off12 + off13 for n in (HIST1, HIST1B, HIST1C, HIST2, HIST2B, HIST2C, 'Search')), '-> %r %r' % (off12, off13))
Q16 = [((Fraction(1, 2), Fraction(5, 2)), 1), ((Fraction(5, 2), Fraction(7, 2)), 2), ((Fraction(7, 2), 4), 3),
       ((4, Fraction(11, 2)), 7), ((Fraction(11, 2), 6), 2)]
def q16_area(lo=0, hi=99):                  # the bars' area from lo to hi km (km x the grid's density unit)
    return sum(max(0, min(b, hi) - max(a, lo)) * h for (a, b), h in Q16)
dec16 = lambda f: str(f.numerator) if f.denominator == 1 else str(float(f))     # 9.5 as the student writes it
# the grid's squares inside the bars: a big square is 0.5 km x 1 unit (2 a km-unit), a small one a fifth of that each way (50)
q16_sq = lambda lo=0, hi=99, per=2: q16_area(lo, hi) * per
# what the student writes: the second row's line as the screen says it, the question's total and the counted squares put in
line = next((l for l in hist2_home if l.startswith('= total ')), '')
put = lambda part, whole: re.sub(r' all$', ' ' + whole, line[2:].replace('total', '340').replace('bar squares a to b', part)) if line else ''
w_big, w_small = put(dec16(q16_sq(3, 5)), dec16(q16_sq())), put(dec16(q16_sq(3, 5, 50)), dec16(q16_sq(per=50)))
calc16 = lambda w: num(w) if re.fullmatch(r'[\d. %s%s]+' % (TIMES, DIV), w) else None   # None while words are left in it
freq16 = [Fraction(340) / q16_area() * (b - a) * h for (a, b), h in Q16]    # frequency = width x density, the scale from 340
even = sum(f * max(0, min(b, 5) - max(a, 3)) / (b - a) for ((a, b), h), f in zip(Q16, freq16))   # spread evenly in each class
check('Jun25 Q16(a)(i) M1 M1 M1 A1 through the line: the big squares in the bars, 34 in all (4 + 4 + 3 + 21 + 2), 19 from 3 to'
      ' 5 km (2 + 3 + 14): %s = 190, the mark scheme\'s 340 / 34 x 19 (python: frequencies %s add to 340, 10 people a big'
      ' square, spread evenly inside each class 190)' % (w_big, [int(f) for f in freq16]),
      w_big == '340 %s 19 %s 34' % (TIMES, DIV) and calc16(w_big) == 190 == even and Fraction(340) / q16_sq() == 10
      and sum(freq16) == 340, '-> %r = %r' % (w_big, calc16(w_big)))
check('Jun25 Q16(a)(i) counted in small squares (0.1 km x 0.2 unit): 850 in all, 475 from 3 to 5 km: %s = 190, the mark'
      ' scheme\'s 340 / 850 x 475' % w_small, w_small == '340 %s 475 %s 850' % (TIMES, DIV) and calc16(w_small) == 190, '-> %r' % w_small)
# no scale on the axis: the line names what to count (the squares in the bars), not an area; the mark scheme's typical solution
# in units (17 for all the bars, 9.5 from 3 to 5 km) is half the big squares and gives the same 190
check('Jun25 Q16(a)(i) the line says to count the bar squares, not "area" (the axis has no scale); the mark scheme\'s 340 / 17 x'
      ' 9.5 in units = 190, the same', HIST2B in hist2_home and not any('area' in l for l in hist2_home)
      and q16_area() * 2 == q16_sq() == 34 and Fraction(340) / q16_area() * q16_area(3, 5) == 190 == calc16(w_big), '-> %r' % hist2_home)
# (a)(ii): the third line's reason with the question's word for the values; python: the class counts allow 30 to 280 from 3 to 5
reason = next((l.split(': ', 1)[1] for l in hist2_home if l.startswith('An estimate: ')), '')
lo16 = sum(f for ((a, b), h), f in zip(Q16, freq16) if 3 <= a and b <= 5)
hi16 = sum(f for ((a, b), h), f in zip(Q16, freq16) if a < 5 and b > 3)
check('Jun25 Q16(a)(ii) E1: "%s": the exact distances are unknown (the mark scheme: the actual distance for each person is'
      ' unknown); python: the bars allow anywhere from %d to %d people from 3 to 5 km' % (reason, lo16, hi16),
      reason.replace('values', 'distances') == 'exact distances unknown' and lo16 == 30 and hi16 == 280 and lo16 < 190 < hi16,
      '-> %r' % reason)
# (b): the side of the long tail from the bars (from the tallest bar to each end), the word the line gives that side
m = re.match(r'Long tail on the (\w+): (\w+) skew$', next((l for l in hist1_home if l.startswith('Long tail ')), ''))
side16, word16 = m.groups() if m else ('?', '?')
(ma, mb), _ = max(Q16, key=lambda bh: bh[1])
tail = 'left' if ma - Q16[0][0][0] > Q16[-1][0][1] - mb else 'right'
mids = [(a + b) / 2 for (a, b), h in Q16]
mean16 = sum(x * f for x, f in zip(mids, freq16)) / 340
cum = [sum(freq16[:i]) for i in range(len(Q16) + 1)]
k = next(i for i in range(len(Q16)) if cum[i + 1] >= 170)
med16 = Q16[k][0][0] + (170 - cum[k]) / freq16[k] * (Q16[k][0][1] - Q16[k][0][0])
check('Jun25 Q16(b) B1: the tail is on the %s (3.5 km of bars left of the tallest, 0.5 km right), the line says %s skew, the'
      ' mark scheme\'s (python: mean %.3f < median %.3f)' % (tail, word16, mean16, med16),
      side16 == tail == 'left' and word16 == 'negative' and mean16 < med16, '-> %r %r' % (side16, word16))
# (c): the second line's reason, true of the bars (widths 2, 1, 0.5, 1.5, 0.5 km)
widths16 = [b - a for (a, b), h in Q16]
check('Jun25 Q16(c) E1: "%s": the bars\' widths %s are not all equal (the mark scheme: class widths are different)'
      % (HIST1B, [dec16(w) for w in widths16]), any(l == 'Used as the class widths differ' for l in hist1_home)
      and len(set(widths16)) > 1, '-> %r' % hist1_home)
# 18. Jun25 Q17: "In a random sample of eight Wednesdays, the number of students who attended is 2 4 3 1 4 5 2 3".
# (a) the mean, (b) "Find the variance of these eight values": B1 1.5, accept AWRT 1.7; (c) R1 needs (b)'s variance. Written
# by hand from the paper and the mark scheme; the values from python's statistics module, not from the screens
check('Jun25 Q17(b) the novice\'s keys: HOME CATALOG VARIANCE lists the 1-Variable row first (dtable(), cpdf() after it), EXE:'
      ' its label and both lines', var_rows[0] == ONEVAR and DTABLE in var_rows and CPDF in var_rows and all(l in var_home for l in (ONEVAR, ONEVAR2, ONEVAR3)),   # crif1: Casio's Variance() rows sit between
      '-> %r %r' % (var_rows, var_home))
check('+ off: VARIANCE EXE draws no row or line', not any(n in t for t in off14 for n in (ONEVAR, ONEVAR2, ONEVAR3, 'Search')),
      '-> %r' % off14)
res = {t: v for x1, y1, t in q17_res for x2, y2, v in q17_res if x1 == 18 and x2 == 126 and y1 == y2}   # Results: name = value
sg17, s17 = res.get(SG + 'x', ''), res.get('sx', '')
check('Jun25 Q17 the lines\' route from HOME (Statistics, the eight values in List 1, Results tab): n=8, %s=3, %sx=%s, sx=%s'
      ' (python: statistics.mean, pstdev, stdev to 9 significant figures)' % (XB, SG, sg17, s17),
      res.get('n') == '8' and res.get(XB) == '%g' % statistics.mean(Q17) and sg17 == '%.9g' % statistics.pstdev(Q17)
      and s17 == '%.9g' % statistics.stdev(Q17), '-> %r' % res)
pv17, sv17 = statistics.pvariance([Fraction(x) for x in Q17]), statistics.variance([Fraction(x) for x in Q17])
try: sq17 = (float(sg17) ** 2, float(s17) ** 2)
except ValueError: sq17 = (0, 0)
check('Jun25 Q17(b) B1: the variance is %sx%s = %.9g (%s n) or sx%s = %.9g (%s (n-1)): python\'s pvariance %s and variance %s, the'
      ' mark scheme\'s 1.5 and AWRT 1.7' % (SG, SQ2, sq17[0], DIV, SQ2, sq17[1], DIV, pv17, sv17),
      pv17 == Fraction(3, 2) and sv17 == Fraction(12, 7) and abs(sq17[0] - 1.5) < 1e-7 and abs(sq17[1] - 12 / 7) < 1e-7
      and round(sq17[1], 1) == 1.7, '-> %r' % (sq17,))
check('Jun25 Q17: TOOLS > Comment, as the row\'s line 3 says: the Comment of these eight values (n=8)',
      'Comment: 1-Variable' in q17_com and any(t.startswith('n=8,') for t in q17_com), '-> %r' % q17_com[:4])
# 19. Jun25 Q13: "The variables A and B have a product moment correlation coefficient of 0.47. Identify which one of the scatter
# diagrams shows the relationship between A and B." B1: the bottom right box. The dots' centres as read from the paper's page 20
# (pdftoppm render, 1786 x 2526 px, each dark round blob inside a diagram's axes; y up), written down here by hand
check('Jun25 Q13 the novice\'s keys: HOME CATALOG SCATTER EXE: the Correlation row and both lines',
      all(l in sc_home for l in (PMCC, PMCC2, PMCC3)), '-> %r' % sc_home)
check('Jun25 Q13 HOME CATALOG CORRELATIO EXE (the question\'s "correlation"): the same lines',
      all(l in co_home for l in (PMCC, PMCC2, PMCC3)), '-> %r' % co_home)
check('+ off: SCATTER EXE draws no row or line', not any(n in t for t in off15 for n in (PMCC, PMCC2, PMCC3, 'Search')),
      '-> %r' % off15)
Q13 = {
    'top left': [(444, 1062), (458, 1041), (468, 1005), (476, 1022), (480, 1046), (485, 1004), (499, 985), (502, 1019), (515, 975),
                 (522, 957), (529, 998), (533, 973), (544, 941), (550, 960), (566, 916), (572, 940), (587, 916), (590, 890),
                 (600, 866), (623, 885)],
    'top right': [(1129, 885), (1152, 866), (1162, 890), (1164, 916), (1180, 940), (1186, 916), (1202, 960), (1208, 941),
                  (1219, 973), (1223, 998), (1230, 957), (1237, 976), (1250, 1019), (1253, 985), (1267, 1004), (1272, 1046),
                  (1276, 1022), (1284, 1005), (1294, 1041), (1308, 1062)],
    'bottom left': [(435, 1618), (471, 1688), (482, 1646), (482, 1604), (484, 1575), (508, 1702), (521, 1667), (536, 1611),
                    (540, 1719), (543, 1645), (545, 1688), (555, 1761), (572, 1696), (573, 1651), (578, 1729), (602, 1681),
                    (606, 1733), (611, 1761), (633, 1698), (646, 1741)],
    'bottom right': [(1122, 1741), (1135, 1698), (1157, 1761), (1163, 1733), (1166, 1681), (1190, 1729), (1196, 1651), (1197, 1695),
                     (1214, 1761), (1223, 1688), (1226, 1645), (1228, 1719), (1232, 1611), (1247, 1667), (1260, 1702), (1285, 1575),
                     (1286, 1604), (1286, 1646), (1298, 1688), (1334, 1618)],
}
r13 = {k: statistics.correlation([x for x, y in p], [-y for x, y in p]) for k, p in Q13.items()}     # page y runs down
slope13 = {k: statistics.linear_regression([x for x, y in p], [-y for x, y in p]).slope for k, p in Q13.items()}
# what the student reads off the screen: "r>0: word, r<0: word" on line 2, "Near 1, -1: word (word); 0: word" on line 3
m2 = re.search(r'r>0: (\w+), r<0: (\w+)', ' '.join(sc_home))
m3 = re.search(r'Near 1, -1: \w+ \(([\w ]+)\); 0: (\w+)', ' '.join(sc_home))
up, down = m2.groups() if m2 else ('?', '?')
line_w, spread_w = m3.groups() if m3 else ('?', '?')
look = {k: up if slope13[k] > 0 else down for k in Q13}             # the diagram's direction in the screen's word
check('Jun25 Q13: the lines\' sign rule fits all four diagrams (python r: %s): r>0 "%s" = the points rise, r<0 "%s" = they fall'
      % (', '.join('%s %.2f' % (k, r13[k]) for k in Q13), up, down),
      (up, down) == ('rise', 'fall') and all((r13[k] > 0) == (look[k] == 'rise') for k in Q13), '-> %r %r' % (m2 and m2.groups(), look))
# the spread: of each pair with the same direction, the one on a line is near 1 or -1, the other is the scattered one
pairs13 = [('top left', 'bottom right'), ('top right', 'bottom left')]
check('Jun25 Q13: "(%s)" near 1 or -1, "%s" toward 0: the two on-a-line diagrams have |r| %.2f, %.2f, the scattered ones %.2f, %.2f'
      % (line_w, spread_w, abs(r13['top left']), abs(r13['top right']), abs(r13['bottom right']), abs(r13['bottom left'])),
      (line_w, spread_w) == ('line', 'scattered') and all(look[a] == look[b] and abs(r13[a]) > 0.9 > abs(r13[b]) for a, b in pairs13),
      '-> %r' % (m3 and m3.groups(),))
# 0.47 through the lines: its sign gives the direction word; nearer 0 than 1, so not strong (line): the scattered one of the two
r = 0.47
rising = [k for k in Q13 if look[k] == (up if r > 0 else down)]
pick = min(rising, key=lambda k: abs(r13[k])) if abs(r) < 0.5 and len(rising) == 2 else max(rising, key=lambda k: abs(r13[k]))
near = min(Q13, key=lambda k: abs(r13[k] - r))
check('Jun25 Q13 B1: r = 0.47 > 0, so the points %s (%s); not near 1, so not on a %s: the %s one, %s (the mark scheme\'s box;'
      ' python: the diagram with r nearest 0.47 is %s, r = %.2f)' % (up, ' or '.join(rising), line_w, spread_w, pick, near, r13[near]),
      sorted(rising) == ['bottom right', 'top left'] and pick == near == 'bottom right', '-> %r %r' % (rising, pick))
# 20. Jun25 Q18(a): "The cholesterol level, X, of an adult can be modelled by a normal distribution with mean 5.7 mmol/l and
# standard deviation 1.2 mmol/l. The lower quartile of X is a and the upper quartile is b. It is given that P(X <= a) = 0.25
# and P(X >= b) = 0.25. Find the interquartile range of X." M1 z = 0.67(45), A1 a in [4.89, 4.9] or b in [6.5, 6.51], M1 b - a
# (or 2(5.7 - a), 2(b - 5.7)), A1 AWFW [1.6, 1.62]. Written by hand from the paper and the mark scheme; python's NormalDist
check('Jun25 Q18(a) the novice\'s keys: HOME CATALOG INTERQUART lists the 1-Variable row first, EXE: its label and both lines,'
      ' "%s" on the second' % ONEVAR3, iq_rows[:1] == [ONEVAR] and all(l in iqr_home for l in (ONEVAR, ONEVAR2, ONEVAR3)),
      '-> %r %r' % (iq_rows, iqr_home))
check('+ off: INTERQUART EXE draws no row or line', not any(n in t for t in off16 for n in (ONEVAR, ONEVAR2, ONEVAR3, 'IQR', 'Search')),
      '-> %r' % off16)
xval = lambda d: next((v for x1, y1, t in d for x2, y2, v in d if x1 == 36 and t == 'x' and x2 == 72 and y1 == y2), '')
X18 = statistics.NormalDist(5.7, 1.2)
a18, b18 = X18.inv_cdf(0.25), X18.inv_cdf(1 - 0.25)      # P(X >= b) = 0.25: P(X < b) = 1 - 0.25 (the complement row)
sa, sb = xval(q18lo), xval(q18hi)
check('Jun25 Q18(a) from HOME: Normal\'s Find form, P(X<x) = 0.25 and 0.75, gives x=%s and x=%s (python NormalDist.inv_cdf to'
      ' 8 significant figures: %.8g, %.8g; the mark scheme\'s a in [4.89, 4.9], b in [6.5, 6.51])' % (sa, sb, a18, b18),
      sa == '%.8g' % a18 and sb == '%.8g' % b18 and 4.89 <= a18 <= 4.9 and 6.5 <= b18 <= 6.51, '-> %r %r' % (sa, sb))
# what the student writes from the line: "IQR = Q3 - Q1", Q1 the lower and Q3 the upper quartile (the box plot row's label
# names them in order: min, Q1, Med, Q3, max), so with the question's names IQR = b - a
m = re.search(r'IQR = (Q\d) - (Q\d)', ' '.join(iqr_home))
order = re.findall(r'Q\d', BOXP)
quart = dict(zip(order, (a18, b18)))
try: iqr18 = float(sb) - float(sa) if m and m.groups() == ('Q3', 'Q1') and order == ['Q1', 'Q3'] else 0
except ValueError: iqr18 = 0
check('Jun25 Q18(a) M1 A1: the line\'s IQR = Q3 - Q1 with Q3 = b = %s, Q1 = a = %s gives %.7f, in [1.6, 1.62] (python: %.7f; the'
      ' mark scheme\'s 2(5.7 - a) = %.7f the same)' % (sb, sa, iqr18, quart.get('Q3', 0) - quart.get('Q1', 0), 2 * (5.7 - a18)),
      1.6 <= iqr18 <= 1.62 and abs(iqr18 - (b18 - a18)) < 1e-6 and abs((b18 - a18) - 2 * (5.7 - a18)) < 1e-9,
      '-> %r %r' % (m and m.groups(), order))
# 21. Jun25 Q19: "Three events X, Y and Z are such that P(X) = P(Y) = 0.38, P(X u Z) = 0.5, P[(X u Y)'] = 0.35, X and Z are
# mutually exclusive." (a) "Find P(Z)": B1 0.12. (b) "Complete the Venn diagram" (page 30: X, Y, Z in a row, X and Z apart; X
# only 0.27 and outside 0.3 printed): M1 M1 A1 0.11 (X and Y), 0.2 (Y only), 0.07 (Y and Z), 0.05 (Z only). (c) "Find
# P[(X n Y) u (Y n Z)]": M1 A1F 0.11 + 0.07 = 0.18. (d) "Find P(Y' | Z')": M1 0.57 / 0.88, A1 57/88 or AWFW [0.647, 0.65].
# (e) "Show that the events Y and Z are not independent": M1 0.38 x 0.12 = 0.0456, R1. Written by hand from the paper and
# the mark scheme; the student's working below uses only what the screens say
F = Fraction
check('Jun25 Q19 the novice\'s keys: HOME CATALOG MUTUALLY, GIVEN, INDEPENDE EXE: the rows and their lines',
      all(l in mutex_home for l in (MUTEX, MUTEX2, MUTEX3))
      and all(l in given_home for l in (GIVEN, 'P(A given B) = P(A and B)%sP(B)' % DIV)) and all(l in indep_home for l in (INDEP, INDEP2, INDEP3)),
      '-> %r %r %r' % (mutex_home, given_home, indep_home))
one19 = next((l.split(' = ', 1)[1] for l in prob_home if l.startswith('P(A) = ')), '')
allof = bool(re.fullmatch(r'all of A %s total \(everyone\)' % DIV, one19))
m = re.match(r'Probabilities \((.+)\) add to (\d+),$', next((l for l in tot_home if l.startswith('Probabilities (')), ''))
kinds, tot19 = (m.group(1).split(', '), F(m.group(2))) if m else ([], None)
check('Jun25 Q19 the novice\'s keys: HOME CATALOG PROBABILIT EXE: "P(A) = all of A %s total (everyone)"; DOWN to "%s" (row %d) EXE:'
      ' probabilities on a Venn diagram add to %s' % (DIV, TOT1, prob_rows.index(TOT1) + 1 if TOT1 in prob_rows else 0, tot19),
      allof and 'Venn' in kinds and tot19 == 1, '-> %r %r' % (prob_home, tot_home))
sym19 = {k: say(v) for k, v in (('XuZ', 'X \u222a Z'), ('notXuY', "(X \u222a Y)'"), ('c', '(X \u2229 Y) \u222a (Y \u2229 Z)'), ('d', "Y' | Z'"))}
check('Jun25 Q19 the screen\'s words: X u Z = "X or Z", (X u Y)\' = "(not (X or Y))", (X n Y) u (Y n Z) = "(X and Y) or (Y and Z)",'
      ' Y\' | Z\' = "(not Y) given (not Z)"', list(sym19.values()) == ['X or Z', '(not (X or Y))', '(X and Y) or (Y and Z)',
      '(not Y) given (not Z)'], '-> %r' % sym19)
# (a): the Mutually exclusive row's "P(A or B) = P(A) + P(B)" with A = X, B = Z
pX = pY = F('0.38')
pXuZ, pnXuY = F('0.5'), F('0.35')
add = next((l for l in mutex_home if l.startswith('P(A or B) = ')), '')
pz = pXuZ - pX if add == 'P(A or B) = P(A) + P(B)' and sym19['XuZ'] == 'X or Z' else None
check('Jun25 Q19(a) B1: "%s" with A = X, B = Z: 0.5 = 0.38 + P(Z), so P(Z) = 0.12' % add, pz == F('0.12'), '-> %r' % pz)
# (b): the diagram's six regions, named by the circles they are in ('XY': in X and Y); the two printed numbers. "all of" an
# event is every region inside it; whenever a fact has one blank left in it, the student fills that blank
venn = {'X': F('0.27'), 'XY': None, 'Y': None, 'YZ': None, 'Z': None, '': F('0.3')}
inside19 = lambda e: [r for r in venn if truth(e, {k: k in r for k in 'XYZ'})]
facts = [('X', pX), ('Y', pY), (sym19['XuZ'], pXuZ), (sym19['notXuY'], pnXuY), ('Z', pz)]
filled = []
for _ in range(len(venn)):
    for e, p in facts:
        rs = inside19(e)
        blank = [r for r in rs if venn[r] is None]
        if allof and tot19 is not None and p is not None and len(blank) == 1:
            venn[blank[0]] = p * tot19 - sum(venn[r] for r in rs if venn[r] is not None)
            filled.append('%s from %s' % (blank[0] or 'outside', e))
done19 = None not in venn.values()
check('Jun25 Q19(b) M1 M1 A1: all of X = 0.27 + X and Y = 0.38, all of not (X or Y) = Z only + 0.3 = 0.35, all of Z = Y and Z +'
      ' Z only = 0.12, all of Y = 0.38: X and Y 0.11, Y only 0.2, Y and Z 0.07, Z only 0.05 (the mark scheme)',
      [venn[k] for k in ('XY', 'Y', 'YZ', 'Z')] == [F('0.11'), F('0.2'), F('0.07'), F('0.05')], '-> %r %r' % (venn, filled))
check('Jun25 Q19(b): on the completed diagram every fact holds (all of X or Z = 0.5 too, not used to fill it) and the six'
      ' regions add to 1, the row\'s total (python Fractions)', done19 and tot19 == 1 and sum(venn.values()) == 1
      and all(sum(venn[r] for r in inside19(e)) == p for e, p in facts), '-> %r' % venn)
allof19 = lambda e: sum(venn[r] for r in inside19(e)) / tot19 if done19 and tot19 else None
pc19 = allof19(sym19['c'])
check('Jun25 Q19(c) M1 A1F: all of (X and Y) or (Y and Z) = 0.11 + 0.07 = 0.18', inside19(sym19['c']) == ['XY', 'YZ']
      and pc19 == F('0.18'), '-> %r %r' % (inside19(sym19['c']), pc19))
# (d): "given" -> the Conditional row; P(not Y and not Z) from the counts row's "all of", P(not Z) from "1 = P(A) + P(A')"'s
# P(not A) = 1 - P(A) and (a)'s 0.12
a_ev, b_ev = sym19['d'].split(' given ') if ' given ' in sym19['d'] else ('', '')
cond19 = next((l.split(' = ', 1)[1] for l in given_home if l.startswith('P(A given B) = ')), '')
pab19 = allof19('%s and %s' % (a_ev, b_ev)) if a_ev else None
w19 = comp.replace('P(A)', dec(pz)) if comp and pz is not None and re.fullmatch(r'\(%s Z\)' % comp_word, b_ev) else ''
p19d = val(cond19, {'P(A and B)': pab19, 'P(B)': num(w19)})
check('Jun25 Q19(d) M1 A1: P(not Y given not Z) = P(not Y and not Z) %s P(not Z) = (0.27 + 0.3) %s (1 - 0.12) = 0.57 %s 0.88 ='
      ' 57/88 = 0.6477, in [0.647, 0.65] (python: X only and outside, over everything outside Z)' % (DIV, DIV, DIV),
      cond19 == 'P(A and B)%sP(B)' % DIV and pab19 == F('0.57') and w19 == '1 - 0.12' and p19d == F(57, 88)
      and done19 and p19d == (venn['X'] + venn['']) / (1 - venn['YZ'] - venn['Z']) and 0.647 <= float(p19d) <= 0.65,
      '-> %r %r %r %r' % (sym19['d'], pab19, w19, p19d))
# (e): the Independent events row with P(Y), (a)'s P(Z), and all of Y and Z from (b)
rule19 = next((l.removesuffix(SOON).split(' = ', 1)[1] for l in indep_home if l.startswith('P(A and B) = ')), '')
not19 = any('not equal' in l and l.endswith('not independent') for l in indep_home)
prod19 = val(rule19.replace(TIMES, '*'), {'P(A)': pY, 'P(B)': pz}) if rule19 else None
joint19 = allof19('Y and Z')
check('Jun25 Q19(e) M1 R1: P(Y) %s P(Z) = 0.38 %s 0.12 = 0.0456 not= P(Y and Z) = 0.07, so not independent (the row\'s words)'
      % (TIMES, TIMES), prod19 == F('0.0456') and joint19 == F('0.07') and prod19 != joint19 and not19, '-> %r %r %r' % (rule19, prod19, joint19))
# counting: 100 equally likely outcomes from the completed diagram (27, 11, 20, 7, 5, 30 in the six regions)
pts = [set(r) for r, p in venn.items() for _ in range(int(p * 100))] if done19 else []
cnt = lambda f: F(sum(bool(f(o)) for o in pts), len(pts)) if pts else None
check('counting 100 outcomes from the diagram: P(X) = P(Y) = 38/100, P(X or Z) = 50/100, P(not (X or Y)) = 35/100, X and Z'
      ' never together, as the question; (c) 18/100, (d) 57 of the 88 not in Z, (e) 38/100 x 12/100 not= 7/100',
      len(pts) == 100 and cnt(lambda o: 'X' in o) == cnt(lambda o: 'Y' in o) == F(38, 100) and cnt(lambda o: o & {'X', 'Z'}) == F(1, 2)
      and cnt(lambda o: not o & {'X', 'Y'}) == F(35, 100) and cnt(lambda o: {'X', 'Z'} <= o) == 0
      and cnt(lambda o: {'X', 'Y'} <= o or {'Y', 'Z'} <= o) == pc19
      and F(sum(not o & {'Y', 'Z'} for o in pts), sum('Z' not in o for o in pts)) == p19d
      and cnt(lambda o: 'Y' in o) * cnt(lambda o: 'Z' in o) != cnt(lambda o: {'Y', 'Z'} <= o), '-> %r' % len(pts))
# 22. Jun19 Q17: brownie masses X ~ N(mu, sigma^2), 10% under 30 g, 80% over 32.5 g; (b)(ii) P(X < 35). "(c) Brownies are
# baked in batches of 13. Calculate the probability that, in a batch of brownies, no more than 3 brownies are less than 35
# grams. You may assume that the masses of brownies are independent of each other." M1 the binomial with n = 13, p = their
# 0.344 (PI by the correct probability), A1F P(Y <= 3) = 0.294 (p in (0.31, 0.37): [0.23, 0.39]). Written by hand from the
# paper and the mark scheme; python's NormalDist and math.comb
check('Jun19 Q17(c) the novice\'s keys: HOME CATALOG NOMORETHAN and BATCH (the question\'s words) EXE, and BINOMIAL DOWN EXE:'
      ' "%s / %s / %s"' % (BINOM, BINOM2, BINOM3),
      all(l in d for d in (nmt_home, batch_home, binom_down) for l in (BINOM, BINOM2, BINOM3)), '-> %r %r %r' % (nmt_home, batch_home, binom_down))
check('+ off: NOMORETHAN EXE draws no row or line', not any(n in t for t in off17 for n in (BINOM, BINOM2, BINOM3, 'Search')),
      '-> %r' % off17)
bw_ppy = statistics.NormalDist(float('%.10g' % bw_mu), float('%.10g' % bw_sg)).cdf(35)
check('Jun19 Q17(b)(ii) from HOME: Normal (X<=) 35 with (a)\'s mu = %.10g, sigma = %.10g gives P(X<=35) = %s (python NormalDist:'
      ' %.10f; the mark scheme\'s FT range for (c) is p in (0.31, 0.37))' % (bw_mu, bw_sg, bw_p, bw_ppy),
      bw_p == '%.10f' % bw_ppy and 0.31 < bw_ppy < 0.37, '-> %r' % bw_qb)
check('Jun19 Q17(c) line 1\'s "x out of n" takes the question\'s 3 out of a batch of 13 to the label\'s Binomial (HOME 3, the'
      ' first row): fields x and Numtrial, default tail (X<=), as "no more than 3" is', bw_fill == {'x': '3', 'n': '13'}
      and all(l in bw_form for l in ('Binomial', 'x', 'Numtrial', 'p', '(X\x10)')), '-> %r %r' % (bw_m and bw_m.groups(), bw_form))
bw_bcdf = lambda n, p, k: sum(math.comb(n, i) * p**i * (1 - p)**(n - i) for i in range(k + 1))
bw_v = next((m.group(1) for m in (re.fullmatch(r'P\(X\x103\)=(0\.\d+)', l) for l in bw_res) if m), '')
bw_w = bw_bcdf(13, Fraction(bw_p), 3) if bw_p else None
check('Jun19 Q17(c) M1 A1 from HOME: x=3, Numtrial=13, p=%s gives P(X<=3)=%s (python math.comb with that p: %.10f; with the full'
      ' p %.10f; the mark scheme\'s 0.294, FT [0.23, 0.39])' % (bw_p, bw_v, bw_w or 0, bw_bcdf(13, statistics.NormalDist(bw_mu, bw_sg).cdf(35), 3)),
      bw_w is not None and bw_v == '%.10f' % bw_w and 0.23 <= bw_w <= 0.39 and round(float(bw_w), 3) == 0.294, '-> %r' % bw_res)
check('Jun19 Q17(c) line 1\'s TOOLS > Conditions: X~B(13, %s) and "1. A fixed number of trials, n=13": the M1\'s model, the'
      ' line\'s n is the form\'s Numtrial' % bw_p, bw_p and 'X~B(13, %s)' % bw_p in bw_cond and '1. A fixed number of trials, n=13' in bw_cond,
      '-> %r' % bw_cond)
# 23. Jun19 Q13: Patrick has 30 attempts at a trick each day, P(falls off) = 0.2 each time, B(30, 0.2). "(c) Patrick has 30
# attempts to perform the trick on each of 5 consecutive days. (i) Calculate the probability that he will fall off his
# skateboard at least 5 times on each of the 5 days." M1 raises their 0.745 ((b)(ii)) to the power 5, A1F AWRT their 0.229.
# Written by hand from the paper and the mark scheme; python's math.comb and Fraction
check('Jun19 Q13(c)(i) the novice\'s keys: HOME CATALOG EACH (the question\'s "on each of the 5 days") EXE: "%s / %s / %s"'
      % (INDEP, INDEP2, INDEP3), all(l in each_home for l in (INDEP, INDEP2, INDEP3)), '-> %r' % each_home)
check('+ off: EACH EXE draws no row or line', not any(n in t for t in off18 for n in (INDEP, INDEP2, INDEP3, 'Search')), '-> %r' % off18)
sk_le4 = sum(math.comb(30, i) * Fraction(1, 5)**i * Fraction(4, 5)**(30 - i) for i in range(5))
check('Jun19 Q13(b)(ii) from HOME: Binomial, Tail (X>=) (row %s), x=5, Numtrial=30, p=0.2 gives P(X>=5) = %s (python: 1 - P(X<=4)'
      ' = 1 - %.10f = %.10f; the mark scheme\'s [0.74, 0.75])' % (sk_tail, sk_p, float(sk_le4), float(1 - sk_le4)),
      sk_p == '%.10f' % float(1 - sk_le4) and 0.74 <= float(1 - sk_le4) <= 0.75, '-> %r %r' % (sk_tails, sk_res))
sk_want = Fraction(sk_p) ** sk_days if sk_p else None
check('Jun19 Q13(c)(i) M1 A1F from HOME: line 1\'s rule "and so on" for the question\'s %d days, %s with each P = %s, typed in'
      ' Calculate gives %s (python with that p: %.10f; with the exact p (1 - P(X<=4))^5 = %.10f; the mark scheme\'s 0.745^5 = 0.229)'
      % (sk_days, sk_expr, sk_p, sk_got[-1] if sk_got else '?', sk_want or 0, float((1 - sk_le4) ** 5)),
      sk_days == 5 and sk_rule == 'P(A and B) = P(A) %s P(B)%s' % (TIMES, SOON) and sk_want is not None
      and sk_got[-1:] == ['%.10f' % sk_want] and round(float(sk_want), 3) == round(float((1 - sk_le4) ** 5), 3) == round(0.745 ** 5, 3) == 0.229,
      '-> %r %r %r' % (sk_rule, sk_typed, sk_got))
# 24. Jun19 Q14: "A survey was conducted into the health of 120 teachers. The survey recorded whether or not they had
# suffered from a range of four health issues in the past year. ... 50 teachers had a low exercise level, 40 teachers had a
# medium exercise level and 30 teachers had a high exercise level." The table, by Low / Medium / High: back trouble 14, 7,
# 10; stress 38, 14, 5; depression 9, 2, 1; headache/migraine 4, 5, 5 (a teacher can have several or none: the cells add to
# 114, the Low column to 65). (a) "Find the probability that a randomly selected teacher: (i) suffers from back trouble and
# has a high exercise level" B1 10/120; "(ii) suffers from depression" M1 9 + 2 + 1 = 12, A1 12/120; "(iii) suffers from
# stress, given that they have a low exercise level" M1 38/x (39 <= x <= 119), A1 38/50. (b) "For teachers in the survey
# with a low exercise level, explain why the events 'suffers from back trouble' and 'suffers from stress' are not mutually
# exclusive": M1 14 + 38 = 52 or 14/50 + 38/50, R1 compared with 50 (or 1). Written by hand from the paper (page 18) and
# the mark scheme; python Fractions
q14 = ('A survey was conducted into the health of 120 teachers. 50 teachers had a low exercise level, 40 teachers had a'
       ' medium exercise level and 30 teachers had a high exercise level.')
q14n = int(re.search(r'health of (\d+) teachers', q14).group(1))
q14lv = {lv: int(n) for n, lv in re.findall(r'(\d+) teachers had a (\w+) exercise level', q14)}
LV14 = ('low', 'medium', 'high')
q14t = {'Back trouble': (14, 7, 10), 'Stress': (38, 14, 5), 'Depression': (9, 2, 1), 'Headache/Migraine': (4, 5, 5)}
cell14 = lambda issue, lv: q14t[issue][LV14.index(lv)]
cells14, low14 = sum(sum(r) for r in q14t.values()), sum(cell14(i, 'low') for i in q14t)
one14 = next((l.split(' = ', 1)[1] for l in prob_home if l.startswith('P(A) = ')), '')
two14 = next((l.split(' = ', 1)[1] for l in prob_home if l.startswith('P(A and B) = ')), '')
# the total the student divides by: "(everyone)" is every teacher in the survey once, the stem's 120; a bare "total" read off
# the table is its cells added (114: the critique's risk)
tot14 = q14n if one14.endswith('total (everyone)') else cells14
put14 = lambda rhs, number: (rhs.replace(' (everyone)', '').replace('number in both', number).replace('all of A', number)
                             .replace('total', str(tot14))) if rhs else ''
w14a = put14(two14, str(cell14('Back trouble', 'high')))
check('Jun19 Q14(a)(i) B1 from HOME (PROBABILIT EXE): back trouble and high exercise, line 2\'s number in both %s total = 10 %s 120'
      ' = 1/12, the total line 1\'s "everyone": the stem\'s 120 teachers, not the 114 the cells add to (python)' % (DIV, DIV),
      two14 == 'number in both %s total' % DIV and w14a == '10 %s 120' % DIV and num(w14a) == F(10, 120) == F(1, 12)
      and cells14 == 114 != q14n == sum(q14lv.values()), '-> %r %r %r' % (one14, two14, w14a))
w14b = put14(one14, '(%s)' % ' + '.join(str(v) for v in q14t['Depression']))
check('Jun19 Q14(a)(ii) M1 A1: depression, line 1\'s all of A %s total = (9 + 2 + 1) %s 120 = 12/120 = 1/10 (the mark scheme\'s'
      ' 9 + 2 + 1 = 12; python)' % (DIV, DIV), w14b == '(9 + 2 + 1) %s 120' % DIV and num(w14b) == F(12, 120) == F(1, 10),
      '-> %r' % w14b)
# (a)(iii): "given" -> the Conditional row; P(stress and low) from line 2, P(low) from line 1 with all of Low = the stem's
# "50 teachers had a low exercise level" (the Low column added is 65, 38/65 is M1 only; the Conditional row's line 2, "everyone
# in B", says which: below)
cond14 = next((l.split(' = ', 1)[1] for l in given_home if l.startswith('P(A given B) = ')), '')
pab14, pb14 = num(put14(two14, str(cell14('Stress', 'low')))), num(put14(one14, str(q14lv['low'])))
p14c = val(cond14, {'P(A and B)': pab14, 'P(B)': pb14})
check('Jun19 Q14(a)(iii) M1 A1 from HOME (GIVEN EXE): P(stress and low) %s P(low) = (38 %s 120) %s (50 %s 120) = 38/50 = 0.76,'
      ' the stem\'s 50 for all of Low (the column\'s 65 gives 38/65, M1 only: 38/x, 39 <= x <= 119)' % (DIV, DIV, DIV, DIV),
      cond14 == 'P(A and B)%sP(B)' % DIV and (pab14, pb14) == (F(38, 120), F(50, 120)) and p14c == F(38, 50) == F(19, 25)
      and low14 == 65 != q14lv['low'] and 39 <= 65 <= 119, '-> %r %r %r' % (cond14, (pab14, pb14), p14c))
# (b): the Mutually exclusive row; "none in both" -> back or stress would be 14 + 38 different low-exercise teachers
mx14 = next((l for l in mutex_home if l.startswith('P(A and B) = 0')), '')
add14 = next((l.split(' = ', 1)[1] for l in mutex_home if l.startswith('P(A or B) = ')), '')
none14 = mx14.endswith(': none in both')
either14 = cell14('Back trouble', 'low') + cell14('Stress', 'low') - 0 if none14 else None
pe14 = val(add14, {'P(A)': F(cell14('Back trouble', 'low'), q14lv['low']), 'P(B)': F(cell14('Stress', 'low'), q14lv['low'])})
check('Jun19 Q14(b) M1 R1 from HOME (MUTUALLY EXE): "%s" -> back or stress would be 14 + 38 = 52 teachers, more than the 50'
      ' with low exercise (line 2: 14/50 + 38/50 = 26/25 > 1), so some have both: not mutually exclusive (the mark scheme)' % mx14,
      mx14 == MUTEX2 and add14 == 'P(A) + P(B)' and either14 == 52 > q14lv['low'] == 50 and pe14 == F(26, 25) > 1,
      '-> %r %r %r' % (mutex_home, either14, pe14))
# counting: 120 teachers built from the table, each level's issues handed out in turn (a teacher gets a second only when
# every teacher of the level has one; Medium and High have teachers with none), one chosen at random
staff14 = []
for lv in LV14:
    people = [set() for _ in range(q14lv[lv])]
    for k, issue in enumerate(i for i in q14t for _ in range(cell14(i, lv))): people[k % len(people)].add(issue)
    staff14 += [(lv, p) for p in people]
c14 = lambda f: sum(bool(f(lv, p)) for lv, p in staff14)
lows = [p for lv, p in staff14 if lv == 'low']
check('counting 120 teachers from the table: back and high 10/120, depression 12/120, stress given low 38 of the 50 = the lines\''
      ' values; the cells add to 114 and the Low column to 65, so the total is the people (120, 50), not the cells; in Low %d have'
      ' back trouble and stress, and no way of giving 14 of 50 back trouble and 38 stress has none in both (at least 2)'
      % sum({'Back trouble', 'Stress'} <= p for p in lows),
      len(staff14) == q14n and all(c14(lambda lv, p, i=i, l=l: lv == l and i in p) == cell14(i, l) for i in q14t for l in LV14)
      and F(c14(lambda lv, p: lv == 'high' and 'Back trouble' in p), q14n) == num(w14a)
      and F(c14(lambda lv, p: 'Depression' in p), q14n) == num(w14b) and F(sum('Stress' in p for p in lows), len(lows)) == p14c
      and sum(sum(1 for i in q14t if i in p) for lv, p in staff14) == 114 and sum(len(p) for p in lows) == 65
      and sum({'Back trouble', 'Stress'} <= p for p in lows) > 0
      and min(k for k in range(15) if 14 + 38 - k <= 50) == 52 - 50 == 2, '-> %r' % len(staff14))
# (a)(iii) by the Conditional row's line 2 (#132), from HOME (GIVEN EXE): A = stress, B = low exercise, on the 120 teachers.
# "Everyone in B" counts people, the stem's 50 Low teachers, as the counts row's "(everyone)" counts the 120, not the 114 cells;
# the Low column's cells add to 65 (issues: a teacher can have several or none)
a14 = {i for i, (lv, p) in enumerate(staff14) if 'Stress' in p}
b14 = {i for i, (lv, p) in enumerate(staff14) if lv == 'low'}
top14, bot14 = (len(PART2[k](a14, b14)) if k in PART2 else None for k in giv2)
check('Jun19 Q14(a)(iii) M1 A1 from HOME (GIVEN EXE): line 2 "%s": stress teachers who are also Low, %s, over everyone in Low,'
      ' %s, the stem\'s 50 teachers (not the 65 the Low column adds to): %s = 0.76 (the mark scheme\'s 38/50; counting 120)'
      % (GIVEN3, top14, bot14, line2(giv2, a14, b14)),
      GIVEN3 in given_home and (top14, bot14) == (cell14('Stress', 'low'), q14lv['low']) == (38, 50) != (38, low14)
      and low14 == 65 and line2(giv2, a14, b14) == F(38, 50) == p14c, '-> %r %r' % (giv2, (top14, bot14)))
got = calc('%s%s%s' % (top14, DIV, bot14)) if (top14, bot14) == (38, 50) else []
check('Jun19 Q14(a)(iii) from HOME: line 2\'s 38 %s 50 typed in Calculate = %s (the mark scheme\'s 0.76)' % (DIV, got[-1] if got else '?'),
      bool(got) and abs(float(got[-1]) - 0.76) < 1e-9, '-> %r' % got)
check('+ off: MUTUALLY EXE draws no row or line', not any(n in t for t in off19 for n in (MUTEX, MUTEX2, MUTEX3, 'Search')), '-> %r' % off19)
# 25. Jun19 Q16: (b) the sugar test (2014 mean 78.9 g, SD 25.0 g; 2018 sample of 918, mean 80.4 g; changed? 5%). "(c) Another
# test is performed to determine whether the mean amount of fat purchased per person has changed between 2014 and 2018. At
# the 10% significance level, the null hypothesis is rejected. With reference to the 10% significance level, explain why it
# is not necessarily true that there has been a change." E1 the significance level's role in rejecting the null hypothesis
# in error (Type I error accepted), E1 a 10% chance of this: "There is a 10% chance of rejecting null hypothesis in error".
# Written by hand from the paper (pages 23, 24) and the mark scheme; python's statistics.NormalDist
H0 = 'H\xe5\xd0'                                   # H with Casio's subscript 0, as the Assumptions lines write it
check('Jun19 Q16(c) the novice\'s keys: HOME CATALOG LEVEL (the question\'s "10%% significance level") EXE: "%s / %s / %s"'
      % (HYP, HYP2, HYP3), all(l in lv_home for l in (HYP, HYP2, HYP3)), '-> %r' % lv_home)
check('Jun19 Q16(c) from HOME, SIGNIFICAN EXE: the same lines, line 2 names the level\'s place: "%s"' % HYP3,
      all(l in sig_home for l in (HYP, HYP2, HYP3)) and (lv_test, lv_place) == (HYP, 'Which Test?'), '-> %r' % sig_home)
lv_z = (80.4 - 78.9) / (25.0 / math.sqrt(918))            # (b)'s numbers; mu not= 78.9, two tails
lv_p = 2 * (1 - statistics.NormalDist().cdf(lv_z))
lv_scr = {l.split('=')[0]: l.split('=', 1)[1] for l in lv_res if re.fullmatch(r'[zp]=-?\d+\.\d+', l)}
check('Jun19 Q16(c) from HOME as lines 1 and 2 say: Statistics, Setup tab, top row > %s (item %d), 1-Sample Z Test with (b)\'s'
      ' numbers at the question\'s %d%% (Level %s, row found %d down after n): z=%s, p=%s < %s, Reject H0, as (c)\'s "rejected"'
      ' (python: z = %.10g, p = %.10g)' % (lv_test, lv_types.index(lv_test) + 1 if lv_test in lv_types else 0, lv_pc,
                                          '%g' % float(lv_lvl), lv_k, lv_scr.get('z'), lv_scr.get('p'), '%g' % float(lv_lvl), lv_z, lv_p),
      lv_lvl == Fraction(1, 10) and abs(float(lv_scr.get('z', 0)) - lv_z) < 5e-9 and abs(float(lv_scr.get('p', 1)) - lv_p) < 5e-9
      and lv_p < lv_lvl and 'Reject H0' in lv_res, '-> %r' % lv_res)
check('Jun19 Q16(c): the place line 2 names, %s, is on the Setup tab\'s TOOLS (%r), where (c) has no numbers: the default form'
      ' run gives "No data"' % (lv_place, lv_set_tools), lv_place and lv_place in lv_set_tools and 'No data' in lv_nodata,
      '-> %r' % lv_nodata)
def lv_level_line(page):
    """the line after "Significance level:", joined up to the next numbered line or heading (it wraps after "when it is";
    on Assumptions the statnotes stack's #20 puts "If a different sample were used:" / "7. ..." straight after it)"""
    after = page[page.index('Significance level:') + 1:] if 'Significance level:' in page else []
    end = next((k for k, l in enumerate(after) if k and (re.match(r'\d+\. ', l) or l.endswith(':'))), len(after))
    return re.sub(r' +', ' ', ' '.join(after[:end])).strip()
lv_ms = 'There is a 10% chance of rejecting null hypothesis in error'
lv_wline = lv_level_line(lv_wt)
lv_wfill = re.sub(r'^\d+\. ', '', lv_wline).replace('__', str(lv_pc))       # the question's 10 in the blanks
check('Jun19 Q16(c) E1 E1 from HOME with no data: Setup tab TOOLS > %s > %s (the question\'s "mean", row %d): "Significance'
      ' level: / %s"; with the question\'s %d in the blanks "%s", the mark scheme\'s "%s" (H0 the null hypothesis, "when it is'
      ' true (in error)" the Type I error); a blank, not the form\'s Level (0.05)'
      % (lv_place, lv_wrows[lv_wk] if lv_wk >= 0 else None, lv_wk + 1, lv_wline, lv_pc, lv_wfill, lv_ms),
      lv_wt[:2] == ['Which Test?', '1-Sample Z Test'] and re.fullmatch(r'\d+\. __%: a __% chance of rejecting ' + H0
                                                                       + r' when it is true \(in error\)', lv_wline)
      and lv_wfill == '%d%%: a %d%% chance of rejecting %s when it is true (in error)' % (lv_pc, lv_pc, H0)
      and '%d%% chance of rejecting' % lv_pc in lv_ms and lv_ms.endswith('in error'), '-> %r %r' % (lv_wrows, lv_wt))
lv_line = lv_level_line(lv_ass)
check('Jun19 Q16(c) after the run, the same sentence with the level put in: Results tab TOOLS > Assumptions (%r), PGDOWN:'
      ' "Significance level: / %s": the mark scheme\'s "%s" (its %d%% the question\'s)' % (lv_tools, lv_line, lv_ms, lv_pc),
      lv_ass[:1] == ['Assumptions'] and lv_line == '6. %d%%: a %d%% chance of rejecting %s when it is true (in error)' % (lv_pc, lv_pc, H0)
      and '%d%% chance of rejecting' % lv_pc in lv_ms and lv_ms.endswith('in error'), '-> %r' % lv_ass)
check('+ off: LEVEL EXE draws no row or line', not any(n in t for t in off20 for n in (HYP, HYP2, HYP3, 'Search')), '-> %r' % off20)
# 26. Jun19 Q10: "Which of the options below best describes the correlation shown in the diagram below?" Seven crosses, falling
# from left to right almost on a line; tick one of moderate positive, strong positive, moderate negative, strong negative. B1:
# strong negative. The crosses' centres read from the paper's page 12 (pdftoppm render, 909 px wide) by hand; y up
check('Jun19 Q10 the novice\'s keys: HOME CATALOG CORRELATIO lists %s first, EXE: "%s / %s / %s" (near 1 or -1: strong)'
      % (PMCC, PMCC, PMCC2, PMCC3), q10_rows[:1] == [PMCC] and all(l in co_home for l in (PMCC, PMCC2, PMCC3)),
      '-> %r %r' % (q10_rows, co_home))
check('Jun19 Q10: the options\' words, HOME CATALOG STRONG and MODERATE, find nothing (No Match): the question\'s "correlation" is'
      ' the way in', all('No Match' in q10_opt[w] and PMCC not in q10_opt[w] for w in q10_opt), '-> %r' % q10_opt)
q10_r = statistics.correlation([x for x, y in q10_pts], [y for x, y in q10_pts])
q10_slope = statistics.linear_regression([x for x, y in q10_pts], [y for x, y in q10_pts]).slope
q10_m2 = re.search(r'r>0: (\w+), r<0: (\w+)', ' '.join(co_home))
q10_m3 = re.search(r'Near 1, -1: (\w+) \(([\w ]+)\); 0: (\w+)', ' '.join(co_home))
q10_up, q10_down = q10_m2.groups() if q10_m2 else ('?', '?')
q10_str, q10_line, q10_spread = q10_m3.groups() if q10_m3 else ('?', '?', '?')
# the screen's words for the diagram: it falls, so r<0 (a negative r); it lies on a line (r near -1, as Jun25 Q13's on-a-line
# pair, not toward 0), so the word for near 1 or -1
q10_look = q10_up if q10_slope > 0 else q10_down
q10_sign = {q10_up: 'positive', q10_down: 'negative'}.get(q10_look, '?')
q10_word = q10_str if abs(q10_r) > 0.5 else q10_spread
q10_opts = ['moderate positive', 'strong positive', 'moderate negative', 'strong negative']
q10_pick = [o for o in q10_opts if o.split() == [q10_word, q10_sign]]
check('Jun19 Q10 B1: the crosses %s (r<0: %s), on a line ("Near 1, -1: %s (%s)"; python r = %.3f): of the four options the lines pick'
      ' %s, the mark scheme\'s strong negative; "moderate" is on no line' % (q10_look, q10_sign, q10_str, q10_line, q10_r, q10_pick),
      (q10_up, q10_down, q10_str, q10_line, q10_spread) == ('rise', 'fall', 'strong', 'line', 'scattered')
      and q10_r < -0.9 and q10_pick == ['strong negative'] and not any('moderate' in l for l in co_home),
      '-> %r %r' % (q10_m2 and q10_m2.groups(), q10_m3 and q10_m3.groups()))
q10_cr = next((m.group(1) for m in (re.fullmatch(r'r=(-?\d\.\d+), n=7', l) for l in q10_com) if m), '')
check('Jun19 Q10 cross-check from HOME: the crosses in Statistics, 2-Variable, TOOLS > Comment > Correlation: r=%s (python %.4f),'
      ' "Strong negative correlation" (the Comment\'s Strong: |r| >= 0.7), the row\'s word' % (q10_cr, q10_r),
      q10_com[:1] == ['Comment: Correlation'] and q10_cr and abs(float(q10_cr) - q10_r) < 5e-5
      and any(l.endswith('Strong negative correlation') for l in q10_com), '-> %r' % q10_com[:4])
check('+ off: CORRELATIO EXE draws no row or line', not any(n in t for t in off21 for n in (PMCC, PMCC2, PMCC3, 'Search')), '-> %r' % off21)
# 27. Nov21 Q14: "A and B are two events such that P(A n B) = 0.1, P(A' n B') = 0.2, P(B) = 2P(A). (a) Find P(A)": B1 uses
# P(A u B) = P(A) + P(B) - P(A n B) with 0.1 in, B1 uses P(A u B) = 0.8, M1 puts P(B) = 2P(A) in, A1 P(A) = 0.3. "(b) Find
# P(B | A)": M1 0.1 / their P(A), A1F 1/3 (0.3 recurring allowed, not 0.33...). "(c) Determine if A and B are independent
# events": R1 0.3 x 0.6 = 0.18 not= 0.1. Written by hand from the paper (page 20) and the mark scheme; the student's working
# below uses only what the screens say
check('Nov21 Q14 the novice\'s keys: HOME CATALOG EVENTS lists Independent events, the Venn row, then the row (row %d); DOWN to'
      ' the Venn row EXE and to the row EXE: their labels and lines' % (q14_ev.index(ORR) + 1 if ORR in q14_ev else 0),
      q14_ev[:3] == [INDEP, VSYM, ORR] and all(l in q14_venn for l in (VSYM, VSYM2, VSYM3))
      and all(l in q14_home for l in (ORR, ORR2, ORR3)), '-> %r %r %r' % (q14_ev, q14_venn, q14_home))
check('Nov21 Q14 HOME CATALOG UNION: the Venn row first, the row second (row %d), DOWN EXE: the same lines'
      % (q14_un.index(ORR) + 1 if ORR in q14_un else 0), q14_un[:2] == [VSYM, ORR] and all(l in q14_union for l in (ORR, ORR2, ORR3)),
      '-> %r %r' % (q14_un, q14_union))
check('+ off: NEITHER EXE draws no row or line', not any(n in t for t in off22 for n in (ORR, ORR2, ORR3, 'Search')), '-> %r' % off22)
# the givens in the screen's words: the paper's cap (U+2229) is Casio's E6 C4, which the Venn row calls "and"; A' as printed
q14_say = lambda e: e.replace('∩', ' %s ' % sym.get(CAP, '?')).replace('∪', ' %s ' % sym.get(CUP, '?'))
q14_giv = {q14_say(k): F(v) for k, v in (('P(A∩B)', '0.1'), ("P(A'∩B')", '0.2'))}
check('Nov21 Q14 the givens in the Venn row\'s words: P(A n B) = "P(A and B)", P(A\' n B\') = "P(A\' and B\')", as the row\'s lines'
      ' write them', sorted(q14_giv) == sorted(['P(A and B)', "P(A' and B')"]) and 'P(A and B)' in ORR2 and "P(A' and B')" in ORR3,
      '-> %r' % q14_giv)
# (a): line 2 (its words after the last ": " say what it is) with the given put in, then line 1 with P(A and B) and that value
q14_l2 = next((l.split(' = ', 1) for l in q14_home if l.startswith('P(A or B) = P(')), ['', ''])
q14_l3 = next((l.split(' = ', 1) for l in q14_home if l.startswith('P(A or B) = 1')), ['', ''])
q14_rhs3, q14_what = q14_l3[1].rsplit(': ', 1) if ': ' in q14_l3[1] else (q14_l3[1], '')
q14_or = val(q14_rhs3, q14_giv) if q14_rhs3 else None
q14_w1 = '%g = %s' % (q14_or, q14_l2[1].replace('P(A and B)', '%g' % q14_giv['P(A and B)'])) if q14_or is not None and q14_l2[1] else ''
check('Nov21 Q14(a) B1 B1: line 2, %s: P(A or B) = 1 - 0.2 = 0.8; line 1 with 0.1: "0.8 = P(A) + P(B) - 0.1" (the mark scheme\'s'
      ' P(A u B) = 0.8 and its rule with 0.1 in)' % q14_what, q14_l2[0] == q14_l3[0] == 'P(A or B)' and q14_what == 'neither'
      and q14_or == F(4, 5) and q14_w1 == '0.8 = P(A) + P(B) - 0.1', '-> %r %r' % (q14_or, q14_w1))
# M1: the question's P(B) = 2P(A) put in; A1: the equation typed into Equation > Solver (HOME 2, its Solver row by its text),
# P(A) written as the letter A (ALPHA XTT); the result's A=... line
q14_w2 = q14_w1.replace('P(B)', '2P(A)')
q14_eq = q14_w2.replace('P(A)', 'A').replace(' ', '')
Q14K = {'.': 'DOT', '=': 'SHIFT LPAR', 'A': 'ALPHA XTT', '+': 'PLUS', '-': 'MINUS'}
q14_keys = 'HOME 2' + ' DOWN' * (q14_eqmenu.index('Solver') if 'Solver' in q14_eqmenu else 0) + ' OK ' \
           + ' '.join(Q14K.get(c, c) for c in q14_eq) + ' EXE NEXTTAB'
q14_sol = bw_flat(run(q14_keys)) if q14_eq else []
q14_pa = next((F(m.group(1)) for m in (re.fullmatch(r'A=(\d*\.?\d+)', l) for l in q14_sol) if m), None)
# python, the mark scheme's other route (a Venn diagram): the four regions for P(A) = k/1000, A only P(A) - 0.1, B only
# 2P(A) - 0.1, both 0.1; the P(A) whose regions are all >= 0 and leave 0.2 outside
q14_py = [F(k, 1000) for k in range(1001) if F(k, 1000) - F(1, 10) >= 0 and 2 * F(k, 1000) - F(1, 10) >= 0
          and 1 - (F(k, 1000) - F(1, 10)) - (2 * F(k, 1000) - F(1, 10)) - F(1, 10) == F(1, 5)]
check('Nov21 Q14(a) M1 A1: "0.8 = P(A) + 2P(A) - 0.1"; typed from HOME into Equation > Solver (row %d) as %s: A=%s (python: only'
      ' P(A) = 3/10 leaves 0.2 outside A and B)' % (q14_eqmenu.index('Solver') + 1 if 'Solver' in q14_eqmenu else 0, q14_eq, q14_pa),
      q14_w2 == '0.8 = P(A) + 2P(A) - 0.1' and q14_pa == F(3, 10) and q14_py == [F(3, 10)]
      and val(q14_l2[1], {'P(A and B)': F(1, 10), 'P(A)': q14_pa, 'P(B)': 2 * q14_pa}) == q14_or, '-> %r %r %r' % (q14_eq, q14_sol, q14_py))
# (b): P(B | A) in the Venn row's words is "P(B given A)"; the Conditional row is written for A given B, so its A and B swap.
# P(B and A) is the given P(A and B). Typed in Calculate from HOME, then Casio's FORMAT (the answer as a fraction)
q14_b = 'P(B|A)'.replace(bar[0], ' %s ' % bar[1])
q14_rule = next((l for l in given_home if l.startswith('P(A given B) = ')), '').translate(str.maketrans('AB', 'BA'))
q14_lhs, q14_rhs = q14_rule.split(' = ', 1) if ' = ' in q14_rule else ('', '')
q14_pb = val(q14_rhs, {'P(B and A)': q14_giv['P(A and B)'], 'P(A)': q14_pa}) if q14_lhs == q14_b else None
q14_calc = [t for x, y, t in run('HOME OK 0 DOT 1 DIV 0 DOT 3 EXE', maths=True) if re.fullmatch(r'\d*\.\d+', t)]
q14_frac = [t for x, y, t in run('HOME OK 0 DOT 1 DIV 0 DOT 3 EXE FORMAT', maths=True) if re.fullmatch(r'\(\d+\)%s\(\d+\)' % DIV, t)]
check('Nov21 Q14(b) M1 A1F: P(B given A) = P(B and A) %s P(A) = 0.1 %s 0.3 = 1/3 (the Conditional row, A and B swapped; python'
      ' 1/10 over 3/10); Calculate from HOME %s, FORMAT %s: the 1/3 the mark scheme wants' % (DIV, DIV, q14_calc, q14_frac),
      q14_b == 'P(B given A)' and q14_rhs == 'P(B and A)%sP(A)' % DIV and q14_pb == F(1, 3) == F(1, 10) / F(3, 10)
      and q14_calc and abs(float(q14_calc[-1]) - 1 / 3) < 1e-9 and q14_frac[-1:] == ['(1)%s(3)' % DIV], '-> %r %r' % (q14_rule, q14_pb))
# (c): the Independent events row with P(A) from (a) and P(B) = 2P(A) (the question); the row's words for "not equal"
q14_ind = next((l.removesuffix(SOON).split(' = ', 1) for l in indep_home if l.startswith('P(A and B) = ')), ['', ''])
q14_prod = val(q14_ind[1].replace(TIMES, '*'), {'P(A)': q14_pa, 'P(B)': 2 * q14_pa}) if q14_pa is not None and q14_ind[1] else None
q14_not = any('not equal' in l and l.endswith('not independent') for l in indep_home)
q14_c = [t for x, y, t in run('HOME OK 0 DOT 3 MUL 0 DOT 6 EXE', maths=True) if re.fullmatch(r'\d*\.\d+', t)]
check('Nov21 Q14(c) R1: P(A) %s P(B) = 0.3 %s 0.6 = 0.18 (Calculate from HOME: %s) not= P(A and B) = 0.1, so not independent'
      ' (the row\'s words)' % (TIMES, TIMES, q14_c), q14_ind[0] == 'P(A and B)' and q14_prod == F(9, 50) and q14_c[-1:] == ['0.18']
      and q14_prod != q14_giv['P(A and B)'] and q14_not, '-> %r %r' % (q14_ind, q14_prod))
# counting: 10 equally likely outcomes in the four regions (A only 2, both 1, B only 5, neither 2)
q14_out = [set(r) for r, n in (('A', 2), ('AB', 1), ('B', 5), ('', 2)) for _ in range(n)]
q14_cnt = lambda f: F(sum(bool(f(o)) for o in q14_out), len(q14_out))
check('counting 10 outcomes: P(A and B) = 1/10, P(A\' and B\') = 2/10, P(B) = 6/10 = 2 x 3/10, as the question; P(A or B) = 8/10,'
      ' P(A) = 3/10, B in 1 of the 3 in A, 3/10 x 6/10 not= 1/10, as the lines give',
      q14_cnt(lambda o: o == {'A', 'B'}) == q14_giv['P(A and B)'] and q14_cnt(lambda o: not o) == q14_giv["P(A' and B')"]
      and q14_cnt(lambda o: 'B' in o) == 2 * q14_cnt(lambda o: 'A' in o) and q14_cnt(bool) == q14_or and q14_cnt(lambda o: 'A' in o) == q14_pa
      and F(sum('B' in o for o in q14_out if 'A' in o), sum('A' in o for o in q14_out)) == q14_pb and q14_cnt(lambda o: 'A' in o) * q14_cnt(lambda o: 'B' in o) == q14_prod != F(1, 10),
      '-> %r' % len(q14_out))
# the two rows agree: line 1 with P(A and B) = 0 is Mutually exclusive's "P(A or B) = P(A) + P(B)" (Jun19 Q14(b), Jun23 Q11,
# Jun25 Q19(a) use that row, found by MUTUALLY: checked above)
q14_me = next((l.split(' = ', 1)[1] for l in mutex_home if l.startswith('P(A or B) = ')), '')
check('Nov21 Q14 line 1 with P(A and B) = 0 gives Mutually exclusive\'s "P(A or B) = %s" (at P(A), P(B) = 0.2, 0.5 and 0.31, 0.6)' % q14_me,
      q14_me and all(val(q14_l2[1], {'P(A and B)': F(0), 'P(A)': a, 'P(B)': b}) == val(q14_me, {'P(A)': a, 'P(B)': b})
                     for a, b in ((F('0.2'), F('0.5')), (F('0.31'), F('0.6')))), '-> %r %r' % (q14_l2, q14_me))
# 28. Nov21 Q11: "X ~ B(n, p). The mean value of X is 225. The variance of X is 144. Find p. Circle your answer: 0.36, 0.6, 0.64,
# 0.8": B1 0.36 (np = 225, np(1 - p) = 144). Jun24 Q15 (X ~ B(48, 0.175): (a) the mean, (b) show that the variance is 6.93) and
# Jun19 Q13(a) (B(30, 0.2): the mean, the variance) take the same route. Written by hand from the papers and mark schemes
check('Nov21 Q11 the novice\'s keys: HOME CATALOG MEAN lists 1-Variable, the sums row (Jun24 Q14(b)), then the Binomial row; B'
      ' (the question\'s B(n, p)) lists it fourth; DOWN to it, EXE: "%s / %s / %s"' % (BINOM, BINOM2, BINOM3),
      q11_mr[:3] == [ONEVAR, SUMS, BINOM] and q11_br[3:4] == [BINOM]
      and all(l in d for d in (q11_mean, q11_b) for l in (BINOM, BINOM2, BINOM3)), '-> %r %r %r %r' % (q11_mr, q11_br, q11_mean, q11_b))
check('+ off: MEAN DOWN DOWN EXE draws no row or line', not any(n in t for t in off23 for n in (BINOM, BINOM2, BINOM3, 'Search')), '-> %r' % off23)
# the route the lines name, from HOME: the label's app, its Binomial row, TOOLS, then line 1's Conditions; the line under 8
q11_at = next((i for i, l in enumerate(q11_cond) if l.startswith('8. Variance np(1-p)=')), -1)
q11_line = q11_cond[q11_at + 1].strip() if 0 <= q11_at < len(q11_cond) - 1 else ''
check('Nov21 Q11 line 1\'s route from HOME: Distribution, Binomial (row %d), TOOLS, Conditions (row %d), PGDOWN: "7. Mean np=" and'
      ' "8. Variance np(1-p)=", then "%s"' % (q11_dist.index('Binomial') + 1 if 'Binomial' in q11_dist else 0,
      q11_tools.index('Conditions') + 1 if 'Conditions' in q11_tools else 0, q11_line),
      any(l.startswith('7. Mean np=') for l in q11_cond) and q11_at >= 0 and q11_line.startswith('So 1-p=variance%smean' % DIV),
      '-> %r' % q11_cond)
# the line with the question's numbers put in for its words: 1-p first (0.64 is the printed wrong choice), then p
q11_sub = lambda e: Fraction(eval(e.replace('variance', 'Fraction(144)').replace('mean', 'Fraction(225)').replace(DIV, '/'), {'Fraction': Fraction}))
q11_parts = dict(p.split('=', 1) for p in q11_line.removeprefix('So ').split(', ')) if q11_line.count('=') == 2 else {}
q11_q, q11_p = (q11_sub(q11_parts[k]) if k in q11_parts else None for k in ('1-p', 'p'))
# python, from the stem alone: the printed choices whose n = 225/p is whole and gives np(1-p) = 144
q11_ok = [c for c in ('0.36', '0.6', '0.64', '0.8') if (225 / Fraction(c)).denominator == 1 and 225 * (1 - Fraction(c)) == 144]
check('Nov21 Q11 B1: the line with mean 225, variance 144: 1-p = 144 %s 225 = %s (0.64, the trap), p = 1 - 144 %s 225 = %s = 0.36,'
      ' the mark scheme\'s answer and the only choice (python) with a whole n and np(1-p) = 144' % (DIV, q11_q, DIV, q11_p),
      q11_q == Fraction(16, 25) and q11_p == Fraction(9, 25) and q11_ok == ['0.36'] and float(q11_p) == 0.36, '-> %r %r' % (q11_parts, q11_ok))
# the answer back on the screen: n = 225 / 0.36 = 625 and 0.36 typed on the form give the question's mean and variance
q11_n = 225 / Fraction('0.36')
check('Nov21 Q11 checked from HOME: n = 225 / 0.36 = %s, p = 0.36 on the form: "7. Mean np=625%s0.36=225", "8. Variance'
      ' np(1-p)=625%s0.36%s0.64=144" (python: %s, %s)' % (q11_n, TIMES, TIMES, TIMES, q11_n * Fraction('0.36'), q11_n * Fraction('0.36') * Fraction('0.64')),
      q11_n == 625 and '7. Mean np=625%s0.36=225' % TIMES in q11_chk and '8. Variance np(1-p)=625%s0.36%s0.64=144' % (TIMES, TIMES) in q11_chk
      and q11_n * Fraction('0.36') == 225 and q11_n * Fraction('0.36') * Fraction('0.64') == 144, '-> %r' % q11_chk)
# 29. Nov21 Q16: "The discrete random variable X has the probability function P(X = x) = c(7 - 2x) for x = 0, 1, 2, 3; k for
# x = 4; 0 otherwise, where c and k are constants. (a) Show that 16c + k = 1": M1 the probabilities in c (7c, 5c, 3c, c), R1
# all five added to 1, 16c + k = 1. "(b) Given that P(X >= 3) = 5/8, find the values of c and k": M1 c + k = 5/8, A1 c = 1/40,
# k = 3/5. Jun23 Q15(b): "The table shows the probability distribution of the number of previous owners, N" (0.14, 0.37, 0.9k,
# 0.25, 0.4k, 1.7k, 0 for n = 0..5, 6 or more), "Find the value of P(1 <= N < 5)": M1 A1 k = 0.08, M1 A1 0.724. Written by
# hand from the papers (Nov21 page 23, Jun23 page 22) and the mark schemes
check('Nov21 Q16 the novice\'s keys: HOME CATALOG DISCRETE lists the row first, dtable() second (the typed command was the only'
      ' row); EXE: "%s / %s / %s"' % (DTD, DTD2, DTD3), q16_rows[:2] == [DTD, DTABLE] and all(l in q16_home for l in (DTD, DTD2, DTD3)),
      '-> %r %r' % (q16_rows, q16_home))
check('Jun23 Q15(b) the novice\'s keys: HOME CATALOG DISTRIBUTI lists Normal, Binomial, the row (row %d), above dtable() (page 2 on'
      ' the real OS, after Casio\'s ChiCD(), FCD()); DOWN to it, EXE: the same lines' % (q15_rows.index(DTD) + 1 if DTD in q15_rows else 0),
      q15_rows[:3] == [NORMAL, BINOM, DTD] and all(l in q15_home for l in (DTD, DTD2, DTD3)), '-> %r %r' % (q15_rows, q15_home))
check('+ off: DISCRETE EXE draws no row or line', not any(n in t for t in off24 for n in (DTD, DTD2, DTD3, 'Search')), '-> %r' % off24)
# line 1's route: the label's app (HOME 3), the row by its number, the screen it names; line 2's words are the columns'
# headings, and its letters are the questions' own (Jun23: one, k; Nov21: two, c and k)
dt_cols = [t for x, y, t in sorted(dt_screen) if y == 51]
dt_l = re.search(r'\(letters: (\w), or (\w) and (\w)\)$', DTD3 if DTD3 in q16_home else '')
check('line 1\'s route from HOME: Distribution, row %d (DOWN x %d), OK: "%s", columns %r; line 2 names them and the letters %r'
      % (dt_row, dt_row - 1, dt_name, dt_cols, dt_l and dt_l.groups()), dt_row == 9 and dt_name == 'Discrete (Table)'
      and (0, 24, dt_name) in dt_screen and dt_cols == ['x', 'P(X=x)'] and DTD3.startswith(' and '.join(dt_cols) + ' (letters: ')
      and dt_l is not None and dt_l.groups() == ('k', 'c', 'k'), '-> %r' % (dt_screen,))
# (a): python, from the stem: P(X=x) = c(7 - 2x) for x = 0..3 is 7c, 5c, 3c, c; with k they add to 1
q16_cs = [7 - 2 * x for x in range(4)]
q16_sum = '+'.join(p for x, p in q16_tab) + '=1'
q16_eq = '%dc+k=1' % sum(q16_cs)
q16_s = [t for x, y, t in q16_res]
check('Nov21 Q16(a) M1 R1 from HOME: the five P(X=x) typed as python gets them (%s), Find From 3: the Result "%s" (python: %s'
      ' c, one k) and the Working "Total probability = 1: %s" / "So %s"' % (', '.join(p for x, p in q16_tab), q16_eq, ' + '.join(map(str, q16_cs)), q16_sum, q16_eq),
      q16_eq == '16c+k=1' and q16_eq in q16_s and 'Total probability = 1: ' + q16_sum in q16_work and 'So ' + q16_eq in q16_work
      and 'ERROR' not in ' '.join(q16_s), '-> %r %r' % (q16_s, q16_work))
# (b) M1: P(X >= 3) = P(X=3) + P(X=4) in c and k (python: c(7 - 6) = c, and k), on the same screen
q16_ge = '+'.join(['c' if q16_cs[3] == 1 else '%dc' % q16_cs[3], 'k'])
check('Nov21 Q16(b) M1 on the same screen: "P(X%s3)" "=%s" (python: P(X=3) + P(X=4) = %s), and the Working says what to do with it:'
      ' "%s"' % (GE, q16_ge, q16_ge, next((l for l in q16_work if l.startswith('then Equation')), '')),
      'P(X%s3)' % GE in q16_s and q16_ge in q16_s and 'P(X%s3)=P(X=3)+P(X=4)' % GE in q16_work
      and 'then Equation > Simultaneous (c as X, k as Y)' in q16_work, '-> %r %r' % (q16_s, q16_work))
# (b) A1: the two equations the screen wrote, the second set to the question's 5/8, into Equation > Simultaneous from HOME
# (its row by its text, 2 unknowns, a1 X + b1 Y = c1 row by row: c as X, k as Y as the Working says)
lin = lambda e, v: int(re.search(r'(\d*)%s' % v, e).group(1) or 1) if re.search(r'(\d*)%s' % v, e) else 0
q16_e1 = next((t for t in q16_s if re.fullmatch(r'\d*c\+\d*k=1', t)), '')
q16_e2 = next((t for t in q16_s if re.fullmatch(r'\d*c\+\d*k', t)), '')
q16_co = [lin(q16_e1, 'c'), lin(q16_e1, 'k'), F(1), lin(q16_e2, 'c'), lin(q16_e2, 'k'), F(5, 8)]
q16_num = lambda v: ' '.join(str(F(v).numerator)) + ('' if F(v).denominator == 1 else ' FRAC ' + ' '.join(str(F(v).denominator)))
q16_sim = bw_flat(run('HOME 2' + ' DOWN' * (q14_eqmenu.index('Simultaneous') if 'Simultaneous' in q14_eqmenu else 0) + ' OK OK '
                      + ' EXE '.join(q16_num(v) for v in q16_co) + ' EXE EXE', maths=True))
# python, from the stem alone: sum c(7 - 2x) + k = 1 and c(7 - 6) + k = 5/8 (Cramer's rule)
q16_a, q16_b = (sum(q16_cs), 1, F(1)), (q16_cs[3], 1, F(5, 8))
q16_det = q16_a[0] * q16_b[1] - q16_b[0] * q16_a[1]
q16_c = (q16_a[2] * q16_b[1] - q16_b[2] * q16_a[1]) / q16_det
q16_k = (q16_a[0] * q16_b[2] - q16_b[0] * q16_a[2]) / q16_det
check('Nov21 Q16(b) A1 from HOME: %s and %s = 5/8 into Equation > Simultaneous: X=0.025, Y=0.6 (python from the stem: c = %s, k = %s,'
      ' the mark scheme\'s 1/40 and 3/5)' % (q16_e1, q16_e2, q16_c, q16_k),
      q16_co == [16, 1, 1, 1, 1, F(5, 8)] and (q16_c, q16_k) == (F(1, 40), F(3, 5)) and 'X%g' % q16_c in q16_sim and 'Y%g' % q16_k in q16_sim
      and '(1)%s(40)' % DIV in q16_sim and q16_c * sum(q16_cs) + q16_k == 1, '-> %r %r' % (q16_co, q16_sim))
# Jun23 Q15(b): python on the printed table: k from the total 1, then P(N = 1) to P(N = 4)
q15_k = (1 - sum(F(p) for x, p in q15_tab if 'k' not in p)) / sum(F(p[:-1]) for x, p in q15_tab if 'k' in p)
q15_p = sum(F(p[:-1]) * q15_k if 'k' in p else F(p) for x, p in q15_tab if 1 <= x < 5)
check('Jun23 Q15(b) M1 A1 M1 A1 from HOME: the table typed (n 0..6), Find %s (shape %d by its text), 1, 5, FORMAT: k=%g,'
      ' P(1%sX<5)=P(1%sX%s4) = %g (python: k = %s, %s; the mark scheme\'s 0.08, 0.724)' % ('P(From%sX<To)' % LE, q15_pick, q15_k, LE, LE, LE, q15_p, q15_k, q15_p),
      (q15_k, q15_p) == (F(2, 25), F(181, 250)) and 'k=%g' % q15_k in q15_res and 'P(1%sX<5)=P(1%sX%s4)' % (LE, LE, LE) in q15_res
      and '%g' % q15_p in q15_res, '-> %r %r' % (q15_shapes, q15_res))
# 30. Nov21 Q18: "(a) The weight, X grams, of jam in a jar can be modelled as a normal variable with mean 372 and a standard
# deviation of 3.5. (i) Find the probability that the weight of jam in a jar is equal to 372 grams." B1 0. "(b) The weight,
# Y grams, of marmalade in a jar can be modelled as a normal variable with mean mu and standard deviation sigma. (i) Given that
# P(Y < 346) = 0.975, show that 346 - mu = 1.96 sigma" (z = 1.96); "(ii) Given also that P(Y < 336) = 0.14, find mu and sigma"
# B1 z = -1.08 (AWFW [-1.1, -1.08]), A1 sigma 3.29 (AWRT 3.3), A1 mu 340 (AWRT). Jun19 Q17 (brownies, X ~ N(mu, sigma^2)): "10%
# of the brownies have a mass less than 30 grams. 80% of the brownies have a mass greater than 32.5 grams. (a) Find the mean
# and standard deviation of X" B1 z AWFW [-1.29, -1.28] or [-0.85, -0.84], A1 sigma AWFW (5.2, 5.9), A1 mu AWFW (37.1, 37.5);
# "(b)(i) Find P(X not= 35)" B1 1. Jun23 Q14: "may be modelled by a normal distribution with mean 24 500 kg and standard
# deviation 5 200 kg. (a) State the probability that the mass ... on any given day is not equal to 24 500 kg." B1 1.
# Written by hand from the papers and the mark schemes; python's statistics.NormalDist
check('Nov21 Q18(a)(i), Jun19 Q17(b)(i) the novice\'s keys: HOME CATALOG NORMAL lists Normal first and the row on page 1 (row %d;'
      ' the real OS has Casio\'s Norm() between), DOWN to it by its index, EXE: "%s / %s / %s"'
      % (ntl_rows.index(NTL) + 1 if NTL in ntl_rows else 0, NTL, NTL2, NTL3),
      ntl_rows[:1] == [NORMAL] and NTL in ntl_rows and all(l in ntl_home for l in (NTL, NTL2, NTL3)),
      '-> %r %r' % (ntl_rows, ntl_home))
check('Jun23 Q14(a) the novice\'s keys: HOME CATALOG NOTEQUAL (the question\'s "not equal") EXE: the same three lines',
      all(l in neq_home for l in (NTL, NTL2, NTL3)), '-> %r' % neq_home)
check('+ off: NOTEQUAL EXE draws no row or line', not any(n in t for t in off25 for n in (NTL, NTL2, NTL3, 'Search')), '-> %r' % off25)
# line 1's two values, read from what is drawn
nt_m = next((m for m in (re.fullmatch(r'Conditions: P\(X=a\) = (\d+), P\(X%sa\) = (\d+)' % NE, l) for l in ntl_home) if m), None)
nt_eq, nt_ne = (int(nt_m.group(1)), int(nt_m.group(2))) if nt_m else (None, None)
# python: a Normal's P(a - h < X < a + h) goes to 0 with h (less than 2h x the peak density), so P(X = a) = 0, P(X not= a) = 1
nt_lim = lambda d, a: [d.cdf(a + h) - d.cdf(a - h) for h in (1e-2, 1e-4, 1e-6)]
nt_j, nt_b, nt_c = statistics.NormalDist(372, 3.5), statistics.NormalDist(bw_mu, bw_sg), statistics.NormalDist(24500, 5200)
nt_zero = lambda d, a: all(0 <= v < 2 * h / (d.stdev * math.sqrt(2 * math.pi)) + 1e-12 for v, h in zip(nt_lim(d, a), (1e-2, 1e-4, 1e-6)))
check('Nov21 Q18(a)(i) B1: "equal to 372" with line 1\'s P(X=a) = %s gives P(X=372) = 0 (python: P(372-h < X < 372+h) = %s ->'
      ' 0; the mark scheme\'s 0)' % (nt_eq, ', '.join('%.3g' % v for v in nt_lim(nt_j, 372))), nt_eq == 0 and nt_zero(nt_j, 372), '-> %r' % ntl_home)
check('Jun19 Q17(b)(i) B1: P(X%s35) with line 1\'s P(X%sa) = %s is 1 (python with (a)\'s mu, sigma: 1 - P(35-h < X < 35+h) = %s'
      ' -> 1; the mark scheme\'s 1)' % (NE, NE, nt_ne, ', '.join('%.6g' % (1 - v) for v in nt_lim(nt_b, 35))),
      nt_ne == 1 and nt_eq == 0 and nt_zero(nt_b, 35), '-> %r' % ntl_home)
check('Jun23 Q14(a) B1: "not equal to 24 500 kg" with line 1 from NOTEQUAL is 1 (python: N(24500, 5200^2), 1 - P(24500-h < X <'
      ' 24500+h) -> 1; the mark scheme\'s 1)', NTL2 in neq_home and nt_ne == 1 and nt_zero(nt_c, 24500), '-> %r' % neq_home)
# Nov20 Q17: "The lifetime of Zaple smartphone batteries, X hours, is normally distributed with mean 8 hours and standard
# deviation 1.5 hours. (a)(i) Find P(X not= 8)" B1 1. Written by hand from the paper and the mark scheme
check('Nov20 Q17(a)(i) the novice\'s keys: HOME CATALOG NORMALLY (the stem\'s "normally distributed") lists Normal first and the'
      ' row second, DOWN EXE: "%s / %s / %s"' % (NTL, NTL2, NTL3),
      nly_rows[:2] == [NORMAL, NTL] and all(l in nly_home for l in (NTL, NTL2, NTL3)), '-> %r %r' % (nly_rows, nly_home))
nly_m = next((m for m in (re.fullmatch(r'Conditions: P\(X=a\) = (\d+), P\(X%sa\) = (\d+)' % NE, l) for l in nly_home) if m), None)
nt_z = statistics.NormalDist(8, 1.5)
check('Nov20 Q17(a)(i) B1: P(X%s8) with line 1\'s P(X%sa) = %s (from NORMALLY) is 1 (python: N(8, 1.5^2), 1 - P(8-h < X < 8+h) = %s'
      ' -> 1; the mark scheme\'s 1)' % (NE, NE, nly_m.group(2) if nly_m else '?', ', '.join('%.6g' % (1 - v) for v in nt_lim(nt_z, 8))),
      bool(nly_m) and int(nly_m.group(2)) == 1 and int(nly_m.group(1)) == 0 and nt_zero(nt_z, 8), '-> %r' % nly_home)
check('the lines\' items %r are Normal\'s TOOLS items (%s: HOME 3, row %d, TOOLS %r)' % (nt_items, nt_app, nt_dist.index(nt_app) + 1 if nt_app in nt_dist else 0, nt_tools),
      nt_app == 'Normal' and all(i in nt_tools for i in nt_items) and len(nt_items) == 3, '-> %r' % nt_tools)
check('line 1\'s route from HOME: Normal with Nov21\'s 372, 3.5, TOOLS > %s: "X~N(372, 3.5%s)" and the same fact (P(X=a)=0 and'
      ' P(X%sa)=1)' % (nt_items[0], SQ2, NE), 'Conditions: Normal' in nt_cond and 'X~N(372, 3.5%s)' % SQ2 in nt_cond
      and any('P(X=a)=0 and P(X%sa)=1' % NE in l for l in nt_cond2), '-> %r %r' % (nt_cond, nt_cond2))
# Jun19 Q17(a): python, P(X < 30) = 0.1 and P(X > 32.5) = 0.8 (so P(X < 32.5) = 0.2): bw_mu, bw_sg above
nt_val = lambda res, name: next((float(m.group(1)) for m in (re.fullmatch(r'%s=(-?[\d.]+)' % re.escape(name), l.replace('\x87', '-')) for l in res) if m), None)
nt_mu17, nt_sg17 = nt_val(nt_q17, MU), nt_val(nt_q17, SG)
check('Jun19 Q17(a) B1 M1 M1 A1 M1 A1 A1 from HOME: line 2\'s %s (TOOLS row %d), 30, P(X<x)=0.1, 32.5, "%s" (row %d) 0.8: mu=%s, sigma=%s'
      ' (python NormalDist: %.10g, %.10g; the mark scheme\'s 37.3 in (37.1, 37.5), 5.68 in (5.2, 5.9))'
      % (nt_items[1], nt_tools.index(nt_items[1]) + 1 if nt_items[1] in nt_tools else 0, nt_gt[nt_gtk - 1] if nt_gtk else '?', nt_gtk,
         nt_mu17, nt_sg17, bw_mu, bw_sg),
      nt_mu17 is not None and nt_sg17 is not None and math.isclose(nt_mu17, bw_mu, rel_tol=1e-8) and math.isclose(nt_sg17, bw_sg, rel_tol=1e-8)
      and 37.1 < nt_mu17 < 37.5 and 5.2 < nt_sg17 < 5.9, '-> %r %r' % (nt_gt, nt_q17))
nt_z = statistics.NormalDist()
nt_z1, nt_z2 = nt_z.inv_cdf(0.975), nt_z.inv_cdf(0.14)
nt_s18 = (346 - 336) / (nt_z1 - nt_z2)
nt_m18 = 346 - nt_z1 * nt_s18
nt_zz = nt_val(nt_q18a, 'z')
check('Nov21 Q18(b)(i) from HOME: line 2\'s %s, x=346, P(X<x)=0.975: z=%s (python inv_cdf(0.975) = %.10g; the mark scheme\'s 1.96)'
      % (nt_items[2], nt_zz, nt_z1), nt_zz is not None and math.isclose(nt_zz, nt_z1, rel_tol=1e-9) and round(nt_zz, 2) == 1.96, '-> %r' % nt_q18a)
nt_mu18, nt_sg18 = nt_val(nt_q18b, MU), nt_val(nt_q18b, SG)
check('Nov21 Q18(b)(ii) B1 M1 A1 A1 from HOME: line 2\'s %s, 346 with 0.975, 336 with 0.14: mu=%s, sigma=%s (python: z = %.4f,'
      ' %.4f, mu %.10g, sigma %.10g; the mark scheme\'s 340 and 3.29)' % (nt_items[1], nt_mu18, nt_sg18, nt_z1, nt_z2, nt_m18, nt_s18),
      nt_mu18 is not None and nt_sg18 is not None and math.isclose(nt_mu18, nt_m18, rel_tol=1e-8) and math.isclose(nt_sg18, nt_s18, rel_tol=1e-8)
      and round(nt_mu18) == 340 and round(nt_sg18, 2) == 3.29 and -1.1 <= nt_z2 <= -1.08, '-> %r' % nt_q18b)
# 31. Nov20 Q18 (the paper dated June 2020): "Of the shirts with defects, the proportion of each type of defect is as shown":
# Colour 0.25, Fabric 0.30, Sewing 0.40, Sizing 0.05. "Shirts with defects are packed in boxes of 30 at random. (a) Find the
# probability that: (i) a box contains exactly 5 shirts with a colour defect (ii) a box contains fewer than 15 shirts with a
# sewing defect (iii) a box contains at least 20 shirts which do not have a fabric defect." Mark scheme: (i) M1 B(30, 0.25)
# (PI by the answer), A1 AWRT 0.105; (ii) M1 B(30, 0.40) or P(X < 15) = P(X <= 14) (PI by the answer), A1 AWRT 0.825; (iii) B1
# B(30, 0.70) (PI by the answer), M1 1 - P(X <= 19), A1 AWFW [0.73, 0.7304]. Written by hand from the paper and the mark
# scheme; python's math.comb and Fraction. The binomial is never named: the question's own words find the row
Q18N = 'Shirts with defects are packed in boxes of 30 at random.'
Q18T = {'colour': '0.25', 'fabric': '0.30', 'sewing': '0.40', 'sizing': '0.05'}
Q18A = ['a box contains exactly 5 shirts with a colour defect', 'a box contains fewer than 15 shirts with a sewing defect',
        'a box contains at least 20 shirts which do not have a fabric defect']
SOLVE, TRIGX, FIXPT = 'solve()  Solve Exact', 'trigexact()  Exact sin, cos, tan', 'Fixed-Point Iteration  Equation'
# from HOME (HOME CATALOG, the novice's keys): the question's words list the row; the letters before them and the other
# routes' words keep their first rows (the words are only inside a key word, so the row comes last)
Q18L = [
    ('EXACTLY', BINOM, 'first'), ('FEWERTHAN', BINOM, 'first'), ('BOXES', BINOM, 'first'), ('ATLEAST', ALO, 'first'),
    ('ATLEAST', BINOM, 'second'), ('FEWER', SOLVE, 'first'), ('FEWER', BINOM, 'second'), ('BOX', BOXP, 'first'),
    ('BOX', BINOM, 'second'), ('EXACT', SOLVE, 'first'), ('EXACT', TRIGX, 'second'), ('EXACT', BINOM, 'third'),
    ('NOMORETHAN', BINOM, 'first'), ('BINOMIAL', BINTERM, 'first'), ('BINOMIAL', BINOM, 'second'),
    ('E', 'expand()  Expand', 'first'), ('E', BINOM, 'not listed'), ('EX', SOLVE, 'first'), ('EX', BINOM, 'not listed'),
    ('F', FIXPT, 'first'), ('F', BINOM, 'not listed'), ('FE', SOLVE, 'first'), ('FE', BINOM, 'not listed'),
    ('AT', ALO, 'first'), ('AT', BINOM, 'not listed'), ('BO', BOXP, 'first'), ('BO', BINOM, 'not listed'),
    ('PROBABILIT', PCNT, 'first'), ('PROBABILIT', BINOM, 'not listed'),
]
HS = lambda w: 'HOME CATALOG ' + ' '.join(LETTER[c] for c in w)
with ThreadPoolExecutor(16) as ex:
    q18w = sorted({w for w, _, _ in Q18L})
    q18lists = dict(zip(q18w, ex.map(lambda w: rows(run(HS(w))), q18w)))
    # the novice's keys: the word, DOWN to the row by its text, EXE
    q18e = ['EXACTLY', 'FEWERTHAN', 'BOXES', 'ATLEAST', 'FEWER']
    q18exe = list(ex.map(lambda w: said(run(HS(w) + ' DOWN' * (q18lists[w].index(BINOM) if BINOM in q18lists.get(w, []) else 0)
                                            + ' EXE')), q18e))
    off21 = said(run(SEARCH('EXACTLY') + ' EXE', True))
    # what the lines say, from HOME: the label's Distribution (HOME 3), its Binomial row by its text, the Tail row (OK)
    q18_dist = [t for x, y, t in sorted(run('HOME 3'), key=lambda r: r[1]) if x == 18 and y >= 50]
    Q18D = 'HOME 3' + ' DOWN' * (q18_dist.index('Binomial') if 'Binomial' in q18_dist else 0) + ' OK'
    q18_form = said(run(Q18D))
    q18_tails = [t for x, y, t in sorted(run(Q18D + ' OK'), key=lambda r: r[1]) if x == 127 and t.startswith('(')]
    # "1 = P(A) + P(A')" (PROBABILIT, DOWN to it by its text, EXE): (iii)'s "do not have a fabric defect" is 1 - P(A),
    # typed in Calculate from HOME
    q18_prob = rows(run(HS('PROBABILIT')))
    q18_tot = said(run(HS('PROBABILIT') + ' DOWN' * (q18_prob.index(TOT1) if TOT1 in q18_prob else 0) + ' EXE'))
    q18_not = [t for x, y, t in run('HOME OK 1 MINUS %s EXE' % bw_keys(Q18T['fabric']), maths=True) if re.fullmatch(r'\d+(\.\d+)?', t)]
    q18n = int(re.search(r'boxes of (\d+)', Q18N).group(1))
    q18x = [re.search(r'(?:exactly|fewer than|at least) (\d+) shirts .*?(\w+) defect$', a).groups() for a in Q18A]
    q18p = [Fraction(Q18T[q18x[0][1]]), Fraction(Q18T[q18x[1][1]]), 1 - Fraction(Q18T[q18x[2][1]])]
    q18want = ['(X=)', 'fewer than', '(X\x12)']       # the Tail row each part's word picks: exactly, fewer than, at least
    q18k = [next((str(i + 1) for i, t in enumerate(q18_tails) if w in t), '0') for w in q18want]
    q18typed = [q18p[0], q18p[1], Fraction(q18_not[-1]) if q18_not else Fraction(0)]
    q18res = list(ex.map(lambda i: bw_flat(run(Q18D + ' OK %s DOWN DOWN %s EXE %s EXE %s EXE NEXTTAB' % (q18k[i],
                         bw_keys(q18x[i][0]), bw_keys(str(q18n)), bw_keys('%g' % float(q18typed[i]))))), range(3)))
for w, row, how in Q18L:
    r = q18lists[w]
    ok = {'first': r[:1] == [row], 'second': r[1:2] == [row], 'third': r[2:3] == [row], 'not listed': row not in r}[how]
    check('Nov20 Q18(a) from HOME: search %s: %s %s' % (w, row, how), ok, '-> %r' % r)
for w, got in zip(q18e, q18exe):
    check('Nov20 Q18(a) the novice\'s keys: HOME CATALOG %s%s EXE: "%s / %s / %s"' % (w, '' if w in ('EXACTLY', 'FEWERTHAN', 'BOXES')
          else ' DOWN to the row', BINOM, BINOM2, BINOM3), all(l in got for l in (BINOM, BINOM2, BINOM3)), '-> %r' % got)
check('+ off: EXACTLY EXE draws no row or line', not any(n in t for t in off21 for n in (BINOM, BINOM2, BINOM3, 'Search')), '-> %r' % off21)
check('Nov20 Q18(a) line 1\'s "x out of n" takes the question\'s counts out of a box of %d to the label\'s Distribution (HOME 3),'
      ' Binomial (row %d): fields x, Numtrial, p; Tail rows for the words: %s' % (q18n, q18_dist.index('Binomial') + 1 if 'Binomial'
      in q18_dist else 0, ', '.join('%s %s' % kw for kw in zip(q18k, q18want))), BINOM2.startswith('x out of n') and q18n == 30
      and all(l in q18_form for l in ('Binomial', 'x', 'Numtrial', 'p')) and '0' not in q18k, '-> %r %r' % (q18_form, q18_tails))
q18pmf = lambda n, p, k: math.comb(n, k) * p**k * (1 - p)**(n - k)
q18py = [q18pmf(30, q18p[0], 5), sum(q18pmf(30, q18p[1], k) for k in range(15)), sum(q18pmf(30, q18p[2], k) for k in range(20, 31))]
q18got = [next((m.group(1) for m in (re.fullmatch(pat, l) for l in res) if m), '') for pat, res in
          zip((r'P\(X=5\)=(0\.\d+)', r'P\(X<15\)=P\(X\x1014\)=(0\.\d+)', r'P\(X\x1220\)=(0\.\d+)'), q18res)]
check('Nov20 Q18(a)(i) M1 A1 from HOME: Tail (X=) ("exactly", row %s), x=%s, Numtrial=30, p=%g (colour) gives P(X=5)=%s (python'
      ' math.comb, exact: %.10f; the mark scheme\'s AWRT 0.105)' % (q18k[0], q18x[0][0], float(q18p[0]), q18got[0], q18py[0]),
      q18x[0] == ('5', 'colour') and q18got[0] == '%.10f' % q18py[0] and round(float(q18py[0]), 3) == 0.105, '-> %r' % q18res[0])
check('Nov20 Q18(a)(ii) M1 A1 from HOME: Tail "(X<) fewer than" (row %s), x=%s, Numtrial=30, p=%g (sewing) gives P(X<15)=P(X%s14)'
      '=%s, the M1\'s form (python, exact: %.10f; the mark scheme\'s AWRT 0.825)' % (q18k[1], q18x[1][0], float(q18p[1]), LE, q18got[1], q18py[1]),
      q18x[1] == ('15', 'sewing') and q18got[1] == '%.10f' % q18py[1] and round(float(q18py[1]), 3) == 0.825, '-> %r' % q18res[1])
check('Nov20 Q18(a)(iii) p for "do not have a fabric defect": the "1 = P(A) + P(A\')" row (PROBABILIT, row %d) says "1 - P(A)";'
      ' 1 - %s typed in Calculate from HOME gives %s (python: %g, the B1\'s B(30, 0.70))' % (q18_prob.index(TOT1) + 1 if TOT1 in
      q18_prob else 0, Q18T['fabric'], q18_not[-1] if q18_not else '?', float(q18p[2])), TOT3 in q18_tot and TOT3.endswith('1 - P(A)')
      and q18x[2] == ('20', 'fabric') and q18typed[2] == q18p[2] == Fraction(7, 10), '-> %r %r' % (q18_tot, q18_not))
check('Nov20 Q18(a)(iii) B1 A1 from HOME: Tail (X%s) ("at least", row %s), x=%s, Numtrial=30, p=%g gives P(X%s20)=%s (python, exact:'
      ' 1 - P(X<=19) = 1 - %.10f = %.10f; the mark scheme\'s AWFW [0.73, 0.7304])' % (GE, q18k[2], q18x[2][0], float(q18p[2]), GE, q18got[2],
      1 - q18py[2], q18py[2]), q18got[2] == '%.10f' % q18py[2] and 0.73 <= float(q18py[2]) <= 0.7304, '-> %r' % q18res[2])
# 32. Nov20 Q12 (the paper dated June 2020): "The box plot below summarises the CO2 emissions, in g/km, for cars in the Large
# Data Set from the London and North West regions" (London 39, 119, 142, 168, 346; North West 13, 118, 129, 155, 356, as printed
# on the plot). "(a) Using the box plot, give one comparison of central tendency and one comparison of spread for the two
# regions." Mark scheme: E1 "Compares correctly the medians and infers that London is greater. Must use median only"; E1
# "Compares correctly the ranges and infers that London is less or compares correctly the IQR/SIQR and infers that London's
# IQR/SIQR is greater. Must use range/IQR/SIQR only" (IQR London 49, North West 37). Written by hand from the paper and the
# mark scheme. The Compare row was written for means and SDs (Jun22 Q18(d)); a box plot has neither
Q12P = {'London': (39, 119, 142, 168, 346), 'North West': (13, 118, 129, 155, 356)}
CIRCLE, CIRCLE3, LIMIT = 'circle()  Circle: Centre, Radius', 'circle3()  Circle Through 3 Points', 'limit()  Limit'
HSW = lambda w: 'HOME CATALOG ' + ' '.join('DOT' if c == ' ' else LETTER[c] for c in w)
# from HOME: the question's words list the row; "central tendency" is only inside a key word, so CENTRAL keeps its Paper 1
# rows first and TEND (Paper 1's "tends to") keeps limit(); the other Q12 words keep their rows and never list it
Q12L = [
    ('TENDENCY', CMP, 'first'), ('CENTRAL TENDENCY', CMP, 'first'), ('COMPARISON', CMP, 'first'), ('COMPARISONS', CMP, 'first'),
    ('SPREAD', CMP, 'first'), ('CENTRAL', CIRCLE, 'first'), ('CENTRAL', CIRCLE3, 'second'), ('CENTRAL', CMP, 'third'),
    ('TEND', LIMIT, 'first'), ('CEN', POPN, 'first'), ('CEN', CIRCLE, CMP), ('CENTRE', CIRCLE, 'first'), ('CENTRE', CMP, 'not listed'),
    ('BOX', BOXP, 'first'), ('MEDIAN', ONEVAR, 'first'), ('MEDIAN', CMP, 'not listed'), ('IQR', ONEVAR, 'first'),
    ('IQR', CMP, 'not listed'), ('RANGE', FNRANGE, 'first'), ('RANGE', CMP, 'not listed'),
]
with ThreadPoolExecutor(16) as ex:
    q12w = sorted({w for w, _, _ in Q12L})
    q12lists = dict(zip(q12w, ex.map(lambda w: rows(run(HSW(w))), q12w)))
    # the novice's keys: the word (CENTRAL: DOWN to the row by its text), EXE; the box plot row (BOX EXE) for the five names
    q12e = ['COMPARISON', 'SPREAD', 'TENDENCY', 'CENTRAL TENDENCY', 'CENTRAL']
    q12exe = list(ex.map(lambda w: said(run(HSW(w) + ' DOWN' * (q12lists[w].index(CMP) if CMP in q12lists.get(w, []) else 0)
                                            + ' EXE')), q12e))
    q12box = said(run(HSW('BOX') + ' EXE'))
    off22 = said(run(SEARCH('TENDENCY') + ' EXE', True))
for w, row, how in Q12L:
    r = q12lists[w]
    ok = {'first': r[:1] == [row], 'second': r[1:2] == [row], 'third': r[2:3] == [row], 'not listed': row not in r}.get(how,
         row in r and (how not in r or r.index(row) < r.index(how)))     # a row it must be above, as LIST's
    check('Nov20 Q12(a) from HOME: search %s: %s %s' % (w, row, how if how in ('first', 'second', 'third', 'not listed') else 'above ' + how),
          ok, '-> %r' % r)
for w, got in zip(q12e, q12exe):
    check('Nov20 Q12(a) the novice\'s keys: HOME CATALOG %s%s EXE: "%s / %s / %s"' % (w, ' DOWN to the row' if w == 'CENTRAL'
          else '', CMP, CMP2, CMP3), all(l in got for l in (CMP, CMP2, CMP3)), '-> %r' % got)
check('Nov20 Q12(a) from HOME: BOX EXE names the plot\'s five lines "%s"' % BOXP, BOXP in q12box, '-> %r' % q12box)
check('+ off: TENDENCY EXE draws no row or line', not any(n in t for t in off22 for n in (CMP, CMP2, CMP3, 'Search')), '-> %r' % off22)
# what the student reads: the box plot's five numbers on the Box plot row's five names; after each slash on the Compare
# row, the box plot's statistic, a name of the five or worked out from them as its bracket says
q12names = BOXP.split(': ', 1)[1].split(', ') if BOXP in q12box else []
q12lines = [m.groups() for m in (re.match(CMPRULE, l) for l in q12exe[0]) if m]
def q12stat(region, name, how):
    v = dict(zip(q12names, Q12P[region]))
    if name in v: return v[name]
    m = re.fullmatch(r'(\w+)-(\w+)', how or '')
    return v[m.group(1)] - v[m.group(2)] if m and m.group(1) in v and m.group(2) in v else None
q12vals = {b: {r: q12stat(r, b, how) for r in Q12P} for a, b, how, what in q12lines}
q12said = {b: '%s is %s' % (max(Q12P, key=lambda r: q12vals[b][r] or 0), what) for a, b, how, what in q12lines}
check('Nov20 Q12(a): the plot\'s statistics after the slashes are %s; the box plot\'s five names %s give them for London and'
      ' North West: %s' % (', '.join(q12vals), ', '.join(q12names), q12vals), q12names == ['min', 'Q1', 'Med', 'Q3', 'max']
      and list(q12vals) == ['Med', 'IQR'] and all(None not in v.values() for v in q12vals.values()), '-> %r' % q12lines)
# by hand (python): the medians are the plots' middle lines, the IQR the box's ends (upper quartile - lower quartile)
check('Nov20 Q12(a) E1 (central tendency): the line\'s Med is the median, London 142 > North West 129 (median only: a box plot'
      ' has no mean), so "%s"' % q12said.get('Med'), q12vals.get('Med') == {'London': 142, 'North West': 129} and
      q12said.get('Med') == 'London is higher on average' and 'on average' in q12said['Med'], '-> %r %r' % (q12vals, q12said))
q12iqr = {r: q[3] - q[1] for r, q in Q12P.items()}
check('Nov20 Q12(a) E1 (spread): the line\'s IQR (Q3-Q1) is London 168 - 119 = %d > North West 155 - 118 = %d (the mark'
      ' scheme\'s 49 and 37), so "%s": London\'s IQR is greater' % (q12iqr['London'], q12iqr['North West'], q12said.get('IQR')),
      q12vals.get('IQR') == q12iqr == {'London': 49, 'North West': 37} and q12said.get('IQR') == 'London is more spread',
      '-> %r %r' % (q12vals, q12said))
# the row names the IQR, not the range (Jun22's mark scheme refuses comparisons with "range"); here the range, 307 < 343,
# would give the opposite word (London less spread), which this mark scheme takes as the other route
q12rng = {r: q[4] - q[0] for r, q in Q12P.items()}
check('Nov20 Q12(a): the spread line uses the IQR, one of the mark scheme\'s range/IQR/SIQR, and no "range" is on the row'
      ' (the ranges %d, %d would compare the other way)' % (q12rng['London'], q12rng['North West']),
      [b for a, b, how, what in q12lines] == ['Med', 'IQR'] and q12rng == {'London': 307, 'North West': 343} and not any('range'
      in l.lower() for l in q12exe[0]), '-> %r' % q12exe[0])
q12calc = [t for x, y, t in run('HOME OK 1 6 8 MINUS 1 1 9 EXE 1 5 5 MINUS 1 1 8 EXE', maths=True) if re.fullmatch(r'\d+', t)]
check('Nov20 Q12(a) from HOME: 168 - 119 and 155 - 118 typed in Calculate give 49 and 37', q12calc[-2:] == ['49', '37'], '-> %r' % q12calc)
# the same rule with the data's statistics (before the slash), as Jun24 Q14(c) and Jun25 Q20(d) read it (means and SDs)
q12data = {a: what for a, b, how, what in q12lines}
def q12write(g1, g2, n1, n2):
    return {k: '%s is %s' % (n1 if g1[k] > g2[k] else n2, v) for k, v in q12data.items()}
j24a = {'mean': Fraction(945000, 350), 'SD': math.sqrt(Fraction(2607500000, 350) - Fraction(945000, 350) ** 2)}
j24w = q12write(j24a, {'mean': 3100, 'SD': 325}, 'Village A', 'Village B')
check('Jun24 Q14(c) E1F E1F: Village A 945000/350 = 2700 < 3100, sigma = root(2607500000/350 - 2700^2) = 400 > 325: "%s",'
      ' "%s" (the mark scheme: A less on average, A\'s variation higher)' % (j24w.get('mean'), j24w.get('SD')),
      j24a['mean'] == 2700 and j24a['SD'] == 400 and j24w == {'mean': 'Village B is higher on average', 'SD': 'Village A is more spread'},
      '-> %r' % j24w)
j25w = q12write({'mean': 0.41, 'SD': 0.07}, {'mean': 0.36, 'SD': 0.09}, '2000', '2010')
check('Jun25 Q20(d) E1 E1: 2000 N(0.41, 0.07^2), 2010 N(0.36, 0.09^2): "%s", "%s" (the mark scheme: 2000 greater on average'
      ' and less varied), with "on average" and "spread" and no "range" or "variety"' % (j25w.get('mean'), j25w.get('SD')),
      j25w == {'mean': '2000 is higher on average', 'SD': '2010 is more spread'} and not any(b in v for v in j25w.values()
      for b in ('range', 'variety')), '-> %r' % j25w)
# 33. Nov20 Q13 (the paper dated June 2020): 200 teachers; Male 9, 24, 23 and Female 35, 85, 24 (Primary, Secondary,
# Sixth-form). "(a) A teacher is selected at random. Find the probability that: (i) the teacher is female (ii) the teacher is
# not a sixth-form teacher. (b) Given that a randomly chosen teacher is male, find the probability that this teacher is not a
# primary teacher. (c) Diedre wants to select three different teachers at random to be part of a school project. Calculate
# the probability that all three chosen are secondary teachers." Mark scheme: (a)(i) B1 18/25, (ii) B1 153/200; (b) M1 56
# (9 + 24 + 23), A1 47/56 (AWRT 0.84); (c) M1 109/200 x 108/199 x 107/198 (PI by the answer), A1 AWRT 0.16, "Do not allow 0.16
# coming from incorrect working" ((109/200)^3 = 0.1619, the put-back product). Written by hand from the paper and the mark
# scheme; python's Fraction, math.comb and counting
Q13T = {'Male': (9, 24, 23), 'Female': (35, 85, 24)}
Q13K = ('Primary', 'Secondary', 'Sixth-form')
Q13Q = ('Diedre wants to select three different teachers at random to be part of a school project. Calculate the probability'
        ' that all three chosen are secondary teachers.')
NPB = '2+ picks without replacement'
NPB2, NPB3 = 'Different ones, a of n are A: P(all A)', '= a%sn %s (a-1)%s(n-1) %s (a-2)%s(n-2)...' % (DIV, TIMES, DIV, TIMES, DIV)
# from HOME: the question's CHOSEN lists the counts row first (Q13(a)'s route) and this row second; AQA's "without replacement"
# lists it first; REPLACE(MENT) keep the put-back row first. The critique's label words are not in this one, so N, NOT, BACK,
# PUT BACK, PUT, DIFFEREN, DIFFERENT, ONE never list it (their pages as on #120)
Q13L = [
    ('CHOSEN', PCNT, 'first'), ('CHOSEN', NPB, 'second'), ('CHOSE', PCNT, 'first'), ('CHOSE', NPB, 'second'),
    ('WITHOUT', NPB, 'first'), ('WITHOUTREP', NPB, 'first'), ('WITHOUT REPLACEMENT', NPB, 'first'), ('PICKS', NPB, 'first'),
    ('REPLACEMENT', ALO, 'first'), ('REPLACEMENT', NPB, 'listed'), ('REPLACE', ALO, 'first'), ('REPLACE', NPB, 'listed'),
    ('WITH REPLACEMENT', ALO, 'first'), ('RANDOM', PCNT, 'first'), ('RANDOM', NPB, 'not listed'), ('GIVEN', GIVEN, 'first'),
    ('N', NPB, 'not listed'), ('NO', NPB, 'not listed'), ('NOT', NPB, 'not listed'), ('BACK', ALO, 'listed'),
    ('BACK', NPB, 'not listed'), ('PUT BACK', ALO, 'listed'), ('PUT BACK', NPB, 'not listed'), ('PUT', NPB, 'not listed'),
    ('DIFFEREN', NPB, 'not listed'), ('DIFFERENT', NPB, 'not listed'), ('ONE', NPB, 'not listed'), ('SAME', ALO, 'first'),
]
with ThreadPoolExecutor(16) as ex:
    q13w = sorted({w for w, _, _ in Q13L})
    q13lists = dict(zip(q13w, ex.map(lambda w: rows(run(HSW(w))), q13w)))
    # the novice's keys: the word, DOWN to the row by its text, EXE
    q13e = ['CHOSEN', 'WITHOUT', 'WITHOUT REPLACEMENT', 'PICKS', 'REPLACEMENT']
    q13exe = list(ex.map(lambda w: said(run(HSW(w) + ' DOWN' * (q13lists[w].index(NPB) if NPB in q13lists.get(w, []) else 0)
                                            + ' EXE')), q13e))
    q13cnt = said(run(HSW('CHOSEN') + ' EXE'))             # (a): CHOSEN's first row, as before
    q13giv = said(run(HSW('GIVEN') + ' EXE'))              # (b): the Conditional row
    q13rep = said(run(HSW('REPLACEMENT') + ' EXE'))        # REPLACEMENT's first row: the put-back row, as before
    off23 = said(run(SEARCH('WITHOUT') + ' EXE', True))
for w, row, how in Q13L:
    r = q13lists[w]
    ok = {'first': r[:1] == [row], 'second': r[1:2] == [row], 'listed': row in r, 'not listed': row not in r}[how]
    check('Nov20 Q13 from HOME: search %s: %s %s' % (w, row, how), ok, '-> %r' % r)
for w, got in zip(q13e, q13exe):
    check('Nov20 Q13(c) the novice\'s keys: HOME CATALOG %s%s EXE: "%s / %s / %s"' % (w, '' if q13lists[w][:1] == [NPB]
          else ' DOWN to the row', NPB, NPB2, NPB3), all(l in got for l in (NPB, NPB2, NPB3)), '-> %r' % got)
check('+ off: WITHOUT EXE draws no row or line', not any(n in t for t in off23 for n in (NPB, NPB2, NPB3, 'Search')), '-> %r' % off23)
# what the student reads: line 1 names the case by the question's word and says what a and n are; line 2 is the product,
# one factor a pick, each with one A and one in all fewer than the last (as drawn: the third factor is written)
q13l = q13exe[0]
q13c = next((l for l in q13l if l.startswith('Different ones, ')), '')
q13f = next((l for l in q13l if l.startswith('= ')), '')
q13fac = q13f[2:].removesuffix('...').split(' %s ' % TIMES) if q13f.endswith('...') else []
Q13AN = r'(?<![A-Za-z])[an](?![A-Za-z])'      # the letters a and n alone (not inside a word)
def q13p(fac, a, n):                                   # the line's factors with a and n put in, multiplied
    sub = lambda e: re.sub(Q13AN, lambda m: str(a if m.group() == 'a' else n), e.replace(DIV, '/'))
    return functools.reduce(lambda p, e: p * eval(re.sub(r'(\d+)', r'Fraction(\1)', sub(e)), {'Fraction': Fraction}), fac,
                            Fraction(1)) if fac else None
q13n = sum(map(sum, Q13T.values()))
q13a = sum(v[Q13K.index('Secondary')] for v in Q13T.values())
q13k = {'two': 2, 'three': 3}[re.search(r'select (\w+) different teachers', Q13Q).group(1)]
q13v = q13p(q13fac[:q13k], q13a, q13n)
check('Nov20 Q13(c): "%s" is line 1\'s case ("Different ones"), %d of %d teachers are secondary (a of n are A), and "all three'
      ' chosen are secondary" is P(all A); line 2 has a factor for each of the %d picks' % ('three different teachers', q13a, q13n,
      q13k), 'three different teachers' in Q13Q and q13c == NPB2 and q13c.endswith('P(all A)') and 'all three chosen are secondary'
      in Q13Q and (q13a, q13n) == (109, 200) and len(q13fac) >= q13k == 3, '-> %r %r' % (q13c, q13fac))
q13want = Fraction(math.comb(109, 3), math.comb(200, 3))
check('Nov20 Q13(c) M1 A1: line 2 with a = 109, n = 200 is 109/200 %s 108/199 %s 107/198 = %s = %.10f (python: C(109,3)/C(200,3)'
      ' = 34989/218900; the mark scheme\'s AWRT 0.16), not the put-back (109/200)^3 = %.4f it refuses' % (TIMES, TIMES, q13v,
      float(q13v or 0), float(Fraction(109, 200) ** 3)), q13v == q13want == Fraction(34989, 218900) and round(float(q13v), 2) == 0.16
      and q13v != Fraction(109, 200) ** 3, '-> %r %r' % (q13f, q13v))
# what the novice types in Calculate from HOME: line 2's factors with the numbers put in
q13e2 = TIMES.join(re.sub(Q13AN, lambda m: '%d' % (q13a if m.group() == 'a' else q13n), f) for f in q13fac[:q13k])
q13e2 = re.sub(r'\((\d+)-(\d+)\)', lambda m: str(int(m.group(1)) - int(m.group(2))), q13e2)
q13calc = [t for x, y, t in run('HOME OK ' + ' '.join(CK.get(ch, ch) for ch in q13e2) + ' EXE', maths=True)
           if re.fullmatch(r'\d*\.\d+', t)] if q13fac else []
check('Nov20 Q13(c) from HOME: %s typed in Calculate gives %s (python: %.10f)' % (q13e2, q13calc[-1] if q13calc else '?',
      float(q13want)), q13e2 == '109%s200%s108%s199%s107%s198' % (DIV, TIMES, DIV, TIMES, DIV) and bool(q13calc)
      and abs(float(q13calc[-1]) - float(q13want)) < 1e-9, '-> %r' % q13calc)
# the two rows side by side, by counting on random boxes (a of n are A, 1 to 3 picks): this row's product is P(all A) when the
# picks are kept out (different ones), the put-back row's P(A) x P(A) when they are put back, and neither for the other case
q13put = next((l.split(' = ', 1)[1] for l in q13rep if l.startswith('Put back: P(both A) = ')), '')
q13both = lambda p: eval(q13put.replace('P(A)', repr(p)).replace(TIMES, '*'), {'Fraction': Fraction})
q13r, ok_kept, ok_back, q13diff = random.Random(1320), bool(q13fac), q13put == 'P(A) %s P(A)' % TIMES, 0
for _ in range(40):
    qa, qb = q13r.randint(1, 6), q13r.randint(1, 6)
    qbox, qn = 'A' * qa + 'B' * qb, qa + qb
    for k in range(1, min(3, qn) + 1):
        qkept = [q for q in product(range(qn), repeat=k) if len(set(q)) == k]
        qpk = Fraction(sum(all(qbox[i] == 'A' for i in q) for q in qkept), len(qkept))
        qpb = Fraction(sum(all(qbox[i] == 'A' for i in q) for q in product(range(qn), repeat=k)), qn ** k)   # put back
        ok_kept &= q13p(q13fac[:k], qa, qn) == qpk
        if k == 2:
            ok_back = ok_back and q13both(Fraction(qa, qn)) == qpb     # the put-back row's line, counted put back
            q13diff += ok_back and q13p(q13fac[:2], qa, qn) != qpb and q13both(Fraction(qa, qn)) != qpk
check('counting: line 2\'s first k factors are P(all A) for k = 1, 2, 3 picks kept out on 40 random boxes; REPLACEMENT EXE\'s'
      ' put-back row "%s" is P(both A) put back; for 2 picks each row is wrong for the other case on all 40 (%d)' % (ALO3, q13diff),
      ALO in q13rep and ok_kept and ok_back and q13diff == 40, '-> %r' % q13rep)
# Q13(a), (b) through the rows the question's other words reach, as before: CHOSEN EXE (the counts row) and GIVEN EXE
q13pa = next((l.split(' = ', 1)[1].removesuffix(' (everyone)').replace('all of A', 'X') for l in q13cnt if l.startswith('P(A) = ')), '')
pf = val(q13pa, {'X': Fraction(sum(Q13T['Female'])), 'total': Fraction(q13n)})
pns = val(q13pa, {'X': Fraction(sum(v[0] + v[1] for v in Q13T.values())), 'total': Fraction(q13n)})
check('Nov20 Q13(a) B1 B1 from HOME: CHOSEN EXE still opens "%s": female (35 + 85 + 24) %s 200 = %s, not sixth-form (9 + 24 + 35'
      ' + 85) %s 200 = %s (the mark scheme\'s 18/25, 153/200)' % (PCNT, DIV, pf, DIV, pns), PCNT in q13cnt and pf == Fraction(18, 25)
      and pns == Fraction(153, 200), '-> %r' % q13cnt)
q13cond = next((l.split(' = ', 1)[1] for l in q13giv if l.startswith('P(A given B) = ')), '')
both_ = lambda c: Fraction(c, q13n)                     # the counts row's line 2: number in both / total
pgm = val(q13cond, {'P(A and B)': both_(Q13T['Male'][1] + Q13T['Male'][2]), 'P(B)': both_(sum(Q13T['Male']))})
q13bc = [t for x, y, t in run('HOME OK LPAR 2 4 PLUS 2 3 RPAR DIV LPAR 9 PLUS 2 4 PLUS 2 3 RPAR EXE', maths=True)
         if re.fullmatch(r'\d*\.\d+', t)]
check('Nov20 Q13(b) M1 A1 from HOME: GIVEN EXE, P(not primary given male) = (47%s200) %s (56%s200) = %s; (24 + 23) %s (9 + 24 + 23)'
      ' typed in Calculate gives %s (the mark scheme\'s 47/56, AWRT 0.84)' % (DIV, DIV, DIV, pgm, DIV, q13bc[-1] if q13bc else '?'),
      pgm == Fraction(47, 56) and bool(q13bc) and abs(float(q13bc[-1]) - 47 / 56) < 1e-9 and round(float(pgm), 2) == 0.84,
      '-> %r %r' % (q13giv, q13bc))
# (b) by the Conditional row's line 2 (#132): each teacher is in one column here, so everyone male is the Male row added (56)
staff13 = [(g, k) for g, cnt in Q13T.items() for k, c in zip(Q13K, cnt) for _ in range(c)]
a13 = {i for i, (g, k) in enumerate(staff13) if k != 'Primary'}
b13 = {i for i, (g, k) in enumerate(staff13) if g == 'Male'}
q13g2 = giv_parts(q13giv)
check('Nov20 Q13(b) from HOME (GIVEN EXE): line 2 "%s": male teachers who are also not primary, %d, over everyone male, %d: %s'
      ' (the mark scheme\'s 47/56; counting 200)' % (GIVEN3, len(a13 & b13), len(b13), line2(q13g2, a13, b13)),
      GIVEN3 in q13giv and len(staff13) == q13n and line2(q13g2, a13, b13) == Fraction(47, 56) == pgm, '-> %r' % q13giv)
print('passed %d of %d' % (passed, total))
