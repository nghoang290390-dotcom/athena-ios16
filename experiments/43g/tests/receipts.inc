    REQUIRE(!control && !attempted);
    for (unsigned i=0; i<3; i++) REQUIRE(wants_row('I',"GLI"));
    REQUIRE(!wants_row('I',"GLI"));
    REQUIRE(!wants_row('I',"OTHER"));
    for (unsigned i=0; i<12; i++) REQUIRE(wants_row('E',"UI"));
    REQUIRE(!wants_row('E',"UI"));
    S("glEnable",v_e)(rctx,GL_SCISSOR_TEST);
    S("glScissor",v_iiii)(rctx,9,33,16,16);
    // Three preflight writes must not be counted in either number.
    for (int i=0;i<771;i++) {
        if (i==3 || i==100) k2_ui_ready_after_tests();
        S("glClearColor",v_ffff)(rctx,0,i%2,0,1);
        S("glClear",v_b)(rctx,GL_COLOR_BUFFER_BIT);
        S("glFlush",v_)(rctx);
        S("glFlush",v_)(rctx);
        REQUIRE(glGetError()==GL_NO_ERROR);
        if (i<3) REQUIRE(attempted==0);
    }
    REQUIRE(attempted==4 && accepted==3);
    REQUIRE(!gliDestroyContext(rctx));
    CFRelease(s);
    puts("PASS 43G 768 live GLI writes, 3 preflight and 771 empty flushes excluded, UI receipts 1/256/512, 768 capped, physical_GPU=0");
    return 0;
}
