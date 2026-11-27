Vagrant.configure("2") do |config|
  config.vm.box = "ubuntu/jammy64"
  config.vm.hostname = "ddt-lab"
  config.vm.network "private_network", ip: "192.168.56.21"
  config.vm.provision "shell", inline: <<-SHELL
    apt-get update
    apt-get install -y build-essential make gcc
    cd /vagrant
    make
  SHELL
end
