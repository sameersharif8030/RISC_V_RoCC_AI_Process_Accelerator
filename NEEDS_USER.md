# NEEDS_USER.md — PHASE3_PPA Step 0 blocker (Docker unavailable)

Per PHASE3_PPA.md hard rule #2: "If a step needs sudo or Docker access you do not
have, write NEEDS_USER.md (exact commands, one per line, plus why) and stop at
that point; do not work around it."

Blocked at Step 0 — Environment probe. Docker is not installed and sudo is not
permitted, so `docker pull hpretl:iic-osic-tools:latest` and the containerized
OpenLane/OpenROAD/OpenSTA/Sky130 flow cannot run. Real PPA (Sky130 area/fmax/
power/DRC/LVS/GDSII) therefore remains UNMEASURED pending user action.

## Exact commands the user should run (one per line)

sudo apt-get update
sudo apt-get install -y docker.io
sudo usermod -aG docker $USER
# (log out and back in, or newgrp docker, then re-verify)
docker --version
docker info
docker pull hpretl/iic-osic-tools:latest

## Why (evidence)

- `which docker` -> "command not found" (docker binary absent)
- `docker --version` -> "docker: command not found"
- `docker info` -> "docker: command not found"
- Disk free: 134G avail / 172G total / 19% used on /dev/nvme0n1p5 (`df -h /home`)
- RAM: 7.1Gi total, 559Mi free, 896Mi available (`free -h`)
- hpretl/iic-osic-tools image pulled: N/A (no docker daemon)
- OpenLane/OpenROAD/OpenSTA/Sky130 image pulled: N/A (no docker)
- Local OpenLane/OpenROAD/OpenSTA: ALL MISSING (BUILD_STATE.md Environment table)
- Sky130 PDK: NOT FOUND on filesystem
- No sudo available to install docker per harness autonomy rules

## What is already measured (so P1 proxy results exist even without PPA)

Yosys 0.66 generic synthesis: 0 errors, 0 latches, all 7 modules + top.
Cell/FF/LTP proxies recorded in docs/PHYSICAL_DESIGN.md section 2 and
results/phase7/synth_full_*.log (mac_pe 1958 cells/32 FF; mac_array 34127/640;
post_process 969/9; scratchpad 1343/32/32768 bits; top_accelerator 54212/1183/
132864 bits; rv32im_core 39403/472/1024; top 94676/1769/396032 bits). These are
generic-technology counts, NOT Sky130 area/fmax/power, and are labeled as such.
Real PPA cannot be claimed until the commands above are run and results written
to results/phase3_ppa/.
