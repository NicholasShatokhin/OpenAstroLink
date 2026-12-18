Name:       harbour-openastrolink
Summary:    OpenAstroLink mobile observatory console
Version:    0.1.0
Release:    1
Group:      Qt/Qt
License:    GPL-3.0-or-later
URL:        https://openastro.link
Source0:    %{name}-%{version}.tar.bz2

BuildRequires: pkgconfig(sailfishapp) >= 1.0.2
BuildRequires: pkgconfig(Qt5Core)
BuildRequires: pkgconfig(Qt5Gui)
BuildRequires: pkgconfig(Qt5Qml)
BuildRequires: pkgconfig(Qt5Quick)
BuildRequires: pkgconfig(Qt5Network)
BuildRequires: pkgconfig(Qt5WebSockets)
Requires: sailfishsilica-qt5 >= 0.10.9

%description
Sailfish OS thin client for an OpenAstroLink observatory node.

%prep
%setup -q

%build
%qmake5
%make_build

%install
%qmake5_install
install -d %{buildroot}%{_datadir}/applications
install -m 0644 harbour-openastrolink.desktop %{buildroot}%{_datadir}/applications/harbour-openastrolink.desktop
install -d %{buildroot}%{_datadir}/harbour-openastrolink/qml
cp -a qml/* %{buildroot}%{_datadir}/harbour-openastrolink/qml/

%files
%{_bindir}/harbour-openastrolink
%{_datadir}/applications/harbour-openastrolink.desktop
%{_datadir}/harbour-openastrolink/qml
