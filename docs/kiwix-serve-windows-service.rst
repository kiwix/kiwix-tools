Run kiwix-serve as a Windows service
====================================

Use `WinSW 2.x <https://winsw.github.io/v2/>`_ to run
``kiwix-serve.exe`` in the background and start it automatically at boot.

Setup
-----

1. Open PowerShell as an administrator. Create a directory such as
   ``C:\Program Files\Kiwix Serve`` and extract the Windows
   `kiwix-tools release <https://download.kiwix.org/release/kiwix-tools/>`_
   into it. Keep ``kiwix-serve.exe`` and its accompanying files together.
2. Download the WinSW 2.x executable for your Windows system from the
   `WinSW releases <https://github.com/winsw/winsw/releases/tag/v2.12.0>`_.
   Save it as ``kiwix-serve-service.exe`` alongside ``kiwix-serve.exe``.
   Save :download:`kiwix-serve-service.xml <kiwix-serve-service.xml>`
   there too. WinSW locates its configuration by the matching filename.
3. Put a ZIM file in the directory as ``library.zim`` or edit
   ``<arguments>`` in the XML to point to your ZIM files. Quote each path
   containing spaces. For a library XML file, pass
   ``--library "C:\path to\library.xml"`` in place of the ZIM path.
   Keep ``kiwix-serve`` in the foreground so WinSW can manage it.
4. Create the log directory and grant the built-in Local Service account
   read and execute access to the installation directory and write access
   to the logs. The SID below identifies Local Service on all Windows
   display languages. Give the account read access to any ZIM files or
   library XML stored elsewhere.

   .. code-block:: powershell

      Set-Location 'C:\Program Files\Kiwix Serve'
      New-Item -ItemType Directory -Force logs
      icacls . /grant '*S-1-5-19:(OI)(CI)RX'
      icacls .\logs /grant '*S-1-5-19:(OI)(CI)M'

5. Install and start the service, then open `http://127.0.0.1:8080/
   <http://127.0.0.1:8080/>`_ to check that your library loads.

   .. code-block:: powershell

      .\kiwix-serve-service.exe install
      .\kiwix-serve-service.exe start
      Get-Service KiwixServe

The example listens only on this computer. Change ``--address`` if
you want to serve other clients and configure Windows Firewall for the
chosen address and port.

Manage the service
------------------

Run these commands from the installation directory in an administrator
PowerShell. Check the files in ``logs`` if the service fails to start.

.. code-block:: powershell

   .\kiwix-serve-service.exe stop
   .\kiwix-serve-service.exe start

Stop the service before editing its configuration. To remove it, stop it
and then run:

.. code-block:: powershell

   .\kiwix-serve-service.exe uninstall
