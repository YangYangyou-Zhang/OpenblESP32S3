# Sensor bring-up plus the multicopter geometry and startup scripts rcS uses.
# The rc.mc_* scripts and the airframe files are verbatim copies of
# ROMFS/px4fmu_common/init.d at this fork's PX4 baseline; only the multicopter
# geometries this board ships are included.  Keeping them here means the
# standard airframe selection (SYS_AUTOSTART) and the CA_ROTOR motor-position
# parameters work without pulling in the whole px4fmu_common tree.
px4_add_romfs_files(
	init.d/rcS
	init.d/rc.mc_defaults
	init.d/rc.mc_apps
	init.d/rc.vehicle_setup
	init.d/airframes/4001_quad_x
	init.d/airframes/4099_custom
	init.d/airframes/6001_hexa_x
	init.d/airframes/8001_octo_x
	init.d/airframes/11001_hexa_cox
	init.d/airframes/12001_octo_cox
)
