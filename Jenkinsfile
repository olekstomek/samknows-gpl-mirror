pipeline {
  agent {
    dockerfile {
      dir 'jenkins'
      additionalBuildArgs "--pull --build-arg BASE_IMAGE=fedora:28 --build-arg USER_ID=\$(id -u) --build-arg GROUP_ID=\$(id -g)"
      args  "-v ${env.WORKSPACE}:/opt/samknows/openwrt_skwb8:rw,z"
      reuseNode true
      label 'toolchain_docker'
    }
  }

  options {
    disableConcurrentBuilds()
  }

  stages {
    stage('Build') {
      steps {
        sh label:  'Build production',
           script: 'make defconfig && \
                    make -j $(getconf _NPROCESSORS_ONLN) -l $(( 2 * $(getconf _NPROCESSORS_ONLN) ))'

      }
    }
  }
}
