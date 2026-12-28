/*
 * Deskflow-Pro
 */

#include "deskflow/input/InputOwnershipService.h"

#include <QtTest/QtTest>

class InputOwnershipServiceTests : public QObject
{
  Q_OBJECT

private Q_SLOTS:
  void dropInjectedPointerWhenMeshAndInjected();
  void relayPhysicalWhenMesh();
  void reclaimInjectedMotion();
  void borderSwitchGrace();
};

void InputOwnershipServiceTests::dropInjectedPointerWhenMeshAndInjected()
{
  deskflow::input::InputOwnershipService service;
  QVERIFY(service.shouldDropInjectedPointerEvent(true, true, false));
  QVERIFY(service.shouldDropInjectedKeyEvent(true, false, false));
  QVERIFY(!service.shouldDropInjectedPointerEvent(false, true, false));
}

void InputOwnershipServiceTests::relayPhysicalWhenMesh()
{
  deskflow::input::InputOwnershipService service;
  QVERIFY(service.shouldRelayPointerToActive(true, false, true));
  QVERIFY(!service.shouldRelayPointerToActive(true, true, false));
}

void InputOwnershipServiceTests::reclaimInjectedMotion()
{
  deskflow::input::InputOwnershipService service;
  QVERIFY(!service.shouldReclaimPrimaryFromPointer(true, false, 1, 0, false, 0));
  QVERIFY(!service.shouldReclaimPrimaryFromPointer(true, false, 1, 0, false, 300));
  QVERIFY(service.shouldReclaimPrimaryFromPointer(true, false, 1, 0, false, 600));
}

void InputOwnershipServiceTests::borderSwitchGrace()
{
  deskflow::input::InputOwnershipService service;
  QVERIFY(service.shouldSuppressBorderSwitch(true, 100));
  QVERIFY(service.shouldSuppressBorderSwitch(true, 700));
  QVERIFY(!service.shouldSuppressBorderSwitch(true, 900));
  QVERIFY(!service.shouldSuppressBorderSwitch(false, 100));
}

QTEST_MAIN(InputOwnershipServiceTests)
#include "InputOwnershipServiceTests.moc"