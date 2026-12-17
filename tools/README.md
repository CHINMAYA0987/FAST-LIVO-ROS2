# Offline tools

Helpers that run outside ROS, on files written to `output_dir` (see [docs/running.md](../docs/running.md#files)).

| Tool | Purpose |
| --- | --- |
| [`evaluation/ntu_viral/`](evaluation/ntu_viral) | Convert NTU VIRAL ground truth and FAST-LIVO2 poses to TUM format and evaluate with [evo](https://github.com/MichaelGrupp/evo). Includes reference results. |
| [`pcd_to_mesh.py`](pcd_to_mesh.py) | Build a mesh from saved PCD scans with Open3D (`pip install open3d`); set `SOURCE_DIR` at the top. |
