shopt -s globstar
shopt -s extglob

COLOR_END="\033[0m"
COLOR_RED="\033[1;31;40m"
COLOR_GREEN="\033[1;32;40m"

pr_info()
{
	echo -e ${COLOR_GREEN}${1}${COLOR_END}
}

pr_error()
{
	echo -e ${COLOR_RED}${1}${COLOR_END}
}

pr_info ">>> release  start >>>"

if [ -z "$TOP_DIR" ]; then
	pr_error "Error: You have to config the build environment and then build all first!"
	exit 1
fi

isp_dst_path=$1
#isp_src_path=$(dirname $(realpath "$0"))
isp_src_path=$TOP_DIR/cvi_mpi/modules/isp

if [ -z "$1" ]; then
	pr_error "Error: should specify the target release isp dir path. Exit ..."
	exit 1
elif [ -d $isp_dst_path ]; then
	rm -rf $isp_dst_path
fi

mkdir -p $isp_dst_path

# copy isp -> isp_release
cp -rL $isp_src_path/* $isp_dst_path

# define the var
if [ "$DUAL_OS" == "y" ]; then
	isp_3a_src_path=$isp_src_path/algo_dual_os
	isp_3a_dst_path=$isp_dst_path/algo_dual_os
	rm -rf $isp_dst_path/algo
elif [ "$DUAL_OS" == "n" ]; then
	isp_3a_src_path=$isp_src_path/algo
	isp_3a_dst_path=$isp_dst_path/algo
	rm -rf $isp_dst_path/algo_dual_os
fi

isp_common_src_path=$isp_src_path/common
isp_common_dst_path=$isp_dst_path/common
isp_cv190x_src_path=$isp_src_path/cv190x
isp_cv190x_dst_path=$isp_dst_path/cv190x
isp_platform_src_path=$isp_src_path/platform
isp_platform_dst_path=$isp_dst_path/platform

isp_mw_lib_path=$TOP_DIR/cvi_mpi/lib

# check if the lib exists
isp_release_lib_ls=(
	ae
	af
	awb
	isp_algo
)

for isp_release_lib in ${isp_release_lib_ls[@]}
do
	test -f $isp_mw_lib_path/lib${isp_release_lib}.so && test -f $isp_mw_lib_path/lib${isp_release_lib}.a

	if [ ! $? -eq 0 ]; then
		if [ "$isp_release_lib" == "isp_algo" -a "$DUAL_OS" == "y" ]; then
			echo "dual os, skip the isp_algo!"
		else
			pr_error "Error: release lib: ${isp_release_lib} must be required! Please build all first!"
			rm -rf $isp_dst_path
			exit 1
		fi
	fi
done

# ----------------------------------------
# deal algo
# ----------------------------------------
pr_info "+++ deal algo +++"

cp $isp_mw_lib_path/libae.{so,a} $isp_3a_dst_path/ae/
cp $isp_mw_lib_path/libaf.{so,a} $isp_3a_dst_path/af/
cp $isp_mw_lib_path/libawb.{so,a} $isp_3a_dst_path/awb/

rm -rf $isp_3a_dst_path/{ae,af,awb}/*.c

# ----------------------------------------
# deal common
# ----------------------------------------
pr_info "+++ deal common +++"
rm -rf $isp_common_dst_path/{raw_dump_test,raw_replay_test}

# ----------------------------------------
# deal include
# ----------------------------------------
pr_info "+++ deal include +++"
# do nothing

# ----------------------------------------
# deal cv190x
# ----------------------------------------
pr_info "+++ deal cv190x +++"
rm -rf $isp_cv190x_dst_path/{isp-tool-daemon-cmodel,isp_test,script}

if [ "$DUAL_OS" == "n" ]; then
	rm -rf $isp_cv190x_dst_path/isp_algo/src/*.c
	cp $isp_mw_lib_path/libisp_algo.{so,a} $isp_cv190x_dst_path/isp_algo/src/
	rm -rf $isp_cv190x_dst_path/isp_dual_os
else
	rm -rf $isp_cv190x_dst_path/isp_algo
fi

# ----------------------------------------
# deal platform
# ----------------------------------------
pr_info "+++ deal platform +++"
rm -rf $isp_platform_dst_path/{alios,cmodel}

if [ "$DUAL_OS" == "y" ]; then
	rm -rf $isp_platform_dst_path/linux
elif [ "$DUAL_OS" == "n" ]; then
	rm -rf $isp_platform_dst_path/dual_os_linux
fi

# Makefile.sdk_release -> Makefile
find $isp_dst_path -type f -name "Makefile.sdk_release" | while read -r make_file; do
	makefile_dir=$(dirname $make_file)
	mv -f $make_file $makefile_dir/Makefile
done

# clear the unused dirs and files
del_ls=(
	build
	tmp
	autotest
	.git
	release.sh
	CMakeLists.txt
	isp_version.h
	compile_commands.json
	tmp.txt
	.gitignore
	*.swp
	*.o
)

for del_f_d in ${del_ls[@]}
do
	find $isp_dst_path -name "$del_f_d" -exec rm -rf {} +
done

pr_info "<<< release  end <<<"
