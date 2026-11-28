Building
========

Requirements
------------

* CMake 3.25 or newer (required by the pinned AMReX).
* A C++20 compiler.
* MPI (optional; on by default).
* Python 3 for the tests. Without it the configure step stops, unless
  ``-DDENSEGAS_ENABLE_TESTS=OFF`` is given.

Getting the code
----------------

dense-gas needs three submodules: ERF, the AMReX that ERF pins, and FLUME,
whose shallow-water solver advances the gas layer. ERF's other submodules
(RRTMGP, Noah-MP, WW3, EKAT, GoogleTest) and FLUME's own ERF submodule are not
used by the stand-alone build and need not be fetched.

.. code-block:: bash

   git clone https://github.com/hgopalan/dense-gas.git
   cd dense-gas
   git submodule update --init Submodules/ERF
   git -C Submodules/ERF submodule update --init --depth 1 Submodules/AMReX
   git submodule update --init Submodules/FLUME

``git clone --recursive`` also works. It fetches every submodule of ERF, and
FLUME's copy of ERF.

dense-gas has no AMReX pin of its own. AMReX is built from
``Submodules/ERF/Submodules/AMReX``. The stand-alone build compiles no ERF code.

Only FLUME's ``Source`` folder is built, as the library ``flume_lib``, on the
same AMReX. FLUME pins the same ERF commit as dense-gas at the pinned FLUME
commit; when either pin moves, the two must be moved together, so that
FLUME's sources are built on the AMReX they were tested with. FLUME's sources
are built with FLUME's warning flags, and ``DENSEGAS_WERROR`` does not apply
to them.

Configure, build and test
-------------------------

.. code-block:: bash

   cmake -S . -B build-rel -DCMAKE_BUILD_TYPE=Release
   cmake --build build-rel -j 8
   ctest --test-dir build-rel --output-on-failure

The executable is ``build-rel/densegas``. Without ``CMAKE_BUILD_TYPE`` the build
is ``Release``. Name each build directory
``build-<something>``; those names are ignored by git.

The gas layer grid is two-dimensional. AMReX is built in three dimensions and the
boxes are one cell thick, so the same code can later link with ERF.

CMake options
-------------

.. list-table::
   :header-rows: 1
   :widths: 30 14 56

   * - Option
     - Default
     - Effect
   * - ``DENSEGAS_MPI``
     - ``ON``
     - Build with MPI.
   * - ``DENSEGAS_PRECISION``
     - ``DOUBLE``
     - Floating-point precision: ``DOUBLE`` or ``SINGLE``.
   * - ``DENSEGAS_GPU_BACKEND``
     - ``NONE``
     - GPU backend: ``NONE``, ``CUDA``, ``HIP`` or ``SYCL``. HIP and SYCL need
       the vendor compiler as ``CMAKE_CXX_COMPILER``; HIP also needs
       ``AMReX_AMD_ARCH``. For CUDA on a machine without a GPU, give
       ``CMAKE_CUDA_ARCHITECTURES``: AMReX's default is the GPU of the build
       machine.
   * - ``DENSEGAS_TESTING``
     - ``OFF``
     - Turn on AMReX's assertions and its testing mode, in which new arrays are
       filled with signalling NaNs.
   * - ``DENSEGAS_ENABLE_TESTS``
     - ``ON``
     - Register the tests with CTest. Needs Python 3.
   * - ``DENSEGAS_WERROR``
     - ``OFF``
     - Treat warnings in dense-gas's own sources as errors. CPU builds only: with
       a GPU backend dense-gas adds no warning flags and this option has no
       effect. The continuous integration turns it on.
   * - ``DENSEGAS_MPIEXEC_PREFLAGS``
     - empty
     - Extra ``mpiexec`` flags for the tests, for example ``--oversubscribe``.
       With MPI the tests need a launcher (``MPIEXEC_EXECUTABLE``).

A value of ``DENSEGAS_PRECISION`` or ``DENSEGAS_GPU_BACKEND`` outside its list stops
the configure step.

dense-gas builds without OpenMP, as FLUME does: MPI ranks and GPUs only.
``-DDENSEGAS_OMP=ON``, an option of earlier versions, stops the configure step
with a message that says how to remove it from the cache.

Moving the ERF and FLUME submodules
-----------------------------------

.. code-block:: bash

   git -C Submodules/ERF fetch --tags
   git -C Submodules/ERF checkout <tag-or-commit>
   git -C Submodules/ERF submodule update --init --depth 1 Submodules/AMReX
   git add Submodules/ERF

AMReX moves with ERF, so rebuild and run the tests after moving the pin.

.. code-block:: bash

   git -C Submodules/FLUME fetch
   git -C Submodules/FLUME checkout <commit>
   git add Submodules/FLUME

Move the two together: FLUME's sources are tested on the AMReX of the ERF
commit FLUME pins. The configure step compares that AMReX commit with the one
checked out in ``Submodules/ERF/Submodules/AMReX`` and prints a warning when
they differ. If the clone of ERF does not hold the commit FLUME pins, it
compares the two ERF commits instead.

Building the documentation
--------------------------

.. code-block:: bash

   python -m pip install -r Docs/sphinx_doc/requirements.txt
   sphinx-build -W --keep-going -b html Docs/sphinx_doc Docs/sphinx_doc/_build/html

Warnings are errors, here and in the continuous integration.
