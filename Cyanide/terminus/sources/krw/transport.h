#import <Foundation/Foundation.h>
#import "target.h"

NS_ASSUME_NONNULL_BEGIN

// Identifies the model behavior that the transport must account for. Read
// models have a different retry rule during socket-carrier setup because a
// rejected load can still complete its mapped store.
typedef NS_ENUM(NSUInteger, KRWModelOperation) {
    KRWModelOperationZero,
    KRWModelOperationMaximum,
    KRWModelOperationExactWrite,
    KRWModelOperationRead,
};

@interface KRWModelLoadResult : NSObject
@property(nonatomic) BOOL loaded;
@property(nonatomic) BOOL exceptionRaised;
@property(nonatomic) uint64_t programHandle;
@property(nonatomic) uint32_t numInputs;
@property(nonatomic) uint32_t numOutputs;
@property(nonatomic, copy) NSString *errorChain;
@property(nonatomic, strong, nullable) NSError *loadError;
/// Held loads (loadModelDataHeld:) keep the live model object here until
/// unloadHeldModel: runs; nil for ticket-scheduled loads.
@property(nonatomic, strong, nullable) id modelHandle;
@property(nonatomic, strong, nullable) NSURL *modelURL;
@property(nonatomic, strong, nullable) NSDictionary *modelOptions;
/// Unique per-load journal tag (held-unload logging).
@property(nonatomic, copy, nullable) NSString *tag;
@end

@interface KRWTransport : NSObject

- (BOOL)startForTarget:(const KRWTarget *)target error:(NSError **)error;
- (nullable KRWModelLoadResult *)loadModelData:(NSData *)data
                                     operation:(KRWModelOperation)operation
                                         error:(NSError **)error;
/// Keeps the program mapped after the load: the caller runs its sel0
/// selector against the handle first and then unloads explicitly, the
/// load → sel0 → unload order lara-f2 uses.  Without this the scheduled
/// visibility unload can recycle the program (and its result buffer)
/// before or while the selector reads it, which returns stale content.
- (nullable KRWModelLoadResult *)loadModelDataHeld:(NSData *)data
                                         operation:(KRWModelOperation)operation
                                             error:(NSError **)error;
/// Synchronously unloads a held load.  Returns NO when the program handle
/// stayed nonzero after the unload call.
- (BOOL)unloadHeldModel:(nullable KRWModelLoadResult *)result
                  error:(NSError **)error;
- (BOOL)acknowledgeObservedLoadResult:(KRWModelLoadResult *)result
                                error:(NSError **)error;
- (void)setStopReadRetriesAfterObservedStore:(BOOL)enabled;
- (BOOL)drainPendingUnloadsWithTimeout:(NSTimeInterval)timeout
                                 error:(NSError **)error;

@end

NS_ASSUME_NONNULL_END
