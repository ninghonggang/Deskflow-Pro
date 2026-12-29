/*
 * Deskflow-Pro
 */

#include "deskflow/input/InputOrigin.h"
#include "deskflow/input/InputOwnershipService.h"

#include <QtTest/QtTest>

using deskflow::input::InputOrigin;
using deskflow::input::InputOwnershipService;

class InputOwnershipServiceTests : public QObject
{
  Q_OBJECT

private Q_SLOTS:
  void dropOnlyOutboundEchoPointer();
  void relayExecutionPointerWhenMesh();
  void relayPhysicalWhenMesh();
  void reclaimOnlyLocalPhysical();
  void borderSwitchGrace();
};

void InputOwnershipServiceTests::dropOnlyOutboundEchoPointer()
{
  InputOwnershipService service;
  QVERIFY(service.shouldDropInjectedPointerEvent(true, true, InputOrigin::OutboundEcho));
  QVERIFY(service.shouldDropInjectedKeyEvent(true, false, InputOrigin::OutboundEcho));
  QVERIFY(!service.shouldDropInjectedPointerEvent(true, true, InputOrigin::RelayExecution));
  QVERIFY(!service.shouldDropInjectedPointerEvent(false, true, InputOrigin::OutboundEcho));
}

void InputOwnershipServiceTests::relayExecutionPointerWhenMesh()
{
  InputOwnershipService service;
  QVERIFY(service.shouldRelayPointerToActive(true, false, InputOrigin::RelayExecution));
  QVERIFY(service.shouldRelayKeyToActive(true, true, InputOrigin::RelayExecution));
}

void InputOwnershipServiceTests::relayPhysicalWhenMesh()
{
  InputOwnershipService service;
  QVERIFY(service.shouldRelayPointerToActive(true, false, InputOrigin::LocalPhysical));
  QVERIFY(!service.shouldRelayPointerToActive(true, true, InputOrigin::OutboundEcho));
}

void InputOwnershipServiceTests::reclaimOnlyLocalPhysical()
{
  InputOwnershipService service;
  QVERIFY(!service.shouldReclaimPrimaryFromPointer(true, InputOrigin::OutboundEcho, 1, 0, false, 900));
  QVERIFY(!service.shouldReclaimPrimaryFromPointer(true, InputOrigin::RelayExecution, 1, 0, false, 900));
  QVERIFY(!service.shouldReclaimPrimaryFromPointer(true, InputOrigin::LocalPhysical, 1, 0, false, 300));
  QVERIFY(service.shouldReclaimPrimaryFromPointer(false, InputOrigin::LocalPhysical, 12, 0, false, 900));
}

void InputOwnershipServiceTests::borderSwitchGrace()
{
  InputOwnershipService service;
  QVERIFY(service.shouldSuppressBorderSwitch(true, 100));
  QVERIFY(service.shouldSuppressBorderSwitch(true, 700));
  QVERIFY(service.shouldSuppressBorderSwitch(true, 900));
  QVERIFY(service.shouldSuppressBorderSwitch(true, 1900));
  QVERIFY(!service.shouldSuppressBorderSwitch(true, 2100));
  QVERIFY(!service.shouldSuppressBorderSwitch(false, 100));
}

QTEST_MAIN(InputOwnershipServiceTests)
#include "InputOwnershipServiceTests.moc"