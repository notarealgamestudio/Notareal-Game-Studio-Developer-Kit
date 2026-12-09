# Source
Built from ds/engine/cruise64. get_away_drivers.z64 is the CPU renderer (works on the RG DS Plus).
get_away_drivers_RDP_test.z64 is the same game on the hardware RDP (make CR_MODE=rdp): 463 vs 211 loops per 3600 frames in ParaLLEl, but it uses rdpq and may freeze on the handheld's stock core. No glow/lens pass in this build. Test only.
